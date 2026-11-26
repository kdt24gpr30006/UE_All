// EmberRuins - 守護者の頭脳

#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Navigation/PathFollowingComponent.h"

AERGuardianController::AERGuardianController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AERGuardianController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Guardian = Cast<AERGuardian>(InPawn);
	SetState(EERGuardianState::Patrolling);
}

bool AERGuardianController::CanSee(const AERPlayerCharacter* Player) const
{
	if (!Guardian || !Player || Player->GetHealth()->IsDead())
	{
		return false;
	}

	const FVector Eye = Guardian->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector Target = Player->GetActorLocation() + FVector(0.f, 0.f, 70.f);
	const FVector ToPlayer = Target - Eye;
	const float Distance = ToPlayer.Size();

	if (Distance > Guardian->SightRange)
	{
		return false;
	}

	// 近くにいれば、視野の外でも気づく。それ以外は視野の角度の中だけ
	if (Distance > Guardian->NoticeRadius)
	{
		const float CosAngle = FVector::DotProduct(Guardian->GetActorForwardVector(), ToPlayer.GetSafeNormal());
		if (CosAngle < FMath::Cos(FMath::DegreesToRadians(Guardian->SightHalfAngle)))
		{
			return false;
		}
	}

	// 壁に遮られていないか
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardianSight), false, Guardian);
	Params.AddIgnoredActor(Player);
	// 頭と腰の 2 点のどちらかが見えれば、見えているとする（水路など段差の縁で見失わないように）
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Params))
	{
		return true;
	}
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Player->GetActorLocation() + FVector(0.f, 0.f, 10.f), ECC_Visibility, Params);
}

void AERGuardianController::SetState(EERGuardianState NewState)
{
	if (!Guardian)
	{
		return;
	}

	const bool bChanged = (NewState != State);
	UE_LOG(LogTemp, Log, TEXT("EmberRuins: Guardian state %d -> %d"), (int32)State, (int32)NewState);
	State = NewState;
	SearchElapsed = 0.f;
	Guardian->SetChasing(State == EERGuardianState::Chasing);
	if (bChanged)
	{
		StopMovement();
		Guardian->OnStateChangedBP(State);
	}
}

void AERGuardianController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Guardian)
	{
		return;
	}

	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bSees = CanSee(Player);

	// 死亡後は何もせず巡回へ戻る（再開時にはレベルごと読み込み直される）
	if (!Player || Player->GetHealth()->IsDead())
	{
		if (State != EERGuardianState::Patrolling)
		{
			SetState(EERGuardianState::Patrolling);
		}
		StopMovement();
		return;
	}

	switch (State)
	{
	case EERGuardianState::Patrolling:
		if (bSees)
		{
			SetState(EERGuardianState::Chasing);
			break;
		}
		UpdatePatrol();
		break;

	case EERGuardianState::Chasing:
		if (bSees)
		{
			LastKnownLocation = Player->GetActorLocation();
			LostSightTime = 0.f;
			// 見えている間は、ナビメッシュに頼らず直接向かう（水中など経路が取れない所でも追える）
			FVector Direction = Player->GetActorLocation() - Guardian->GetActorLocation();
			Direction.Z = 0.f;
			if (Direction.SizeSquared() > FMath::Square(5.f))
			{
				Guardian->AddMovementInput(Direction.GetSafeNormal());
			}
		}
		else
		{
			// 見えなくなっても、1.5 秒は最後に見た場所へ向かって追い続ける
			LostSightTime += DeltaSeconds;
			if (LostSightTime < 1.5f)
			{
				FVector Direction = LastKnownLocation - Guardian->GetActorLocation();
				Direction.Z = 0.f;
				if (Direction.SizeSquared() > FMath::Square(60.f))
				{
					Guardian->AddMovementInput(Direction.GetSafeNormal());
				}
				break;
			}
			// 見失った: 最後に見た場所へ向かって探す
			SetState(EERGuardianState::Searching);
			MoveTowards(LastKnownLocation);
		}
		break;

	case EERGuardianState::Searching:
		if (bSees)
		{
			SetState(EERGuardianState::Chasing);
			break;
		}
		UpdateSearch(DeltaSeconds);
		break;
	}
}

void AERGuardianController::MoveTowards(const FVector& Goal, AActor* GoalActor)
{
	// 追跡中（相手がアクタ）は、接触ダメージの届く距離まで詰める。
	// 重なりでの停止を切らないと、半径の分だけ手前で止まってしまう
	const EPathFollowingRequestResult::Type Result = GoalActor
		? MoveToActor(GoalActor, 5.f, false)
		: MoveToLocation(Goal, 60.f);

	if (Result == EPathFollowingRequestResult::Failed)
	{
		// ナビメッシュが無い、または届かない場合は、直線で向かう
		FVector Direction = Goal - Guardian->GetActorLocation();
		Direction.Z = 0.f;
		if (Direction.SizeSquared() > FMath::Square(GoalActor ? 5.f : 60.f))
		{
			Guardian->AddMovementInput(Direction.GetSafeNormal());
		}
	}
}

void AERGuardianController::UpdatePatrol()
{
	if (Guardian->PatrolPoints.Num() == 0)
	{
		return;
	}

	PatrolIndex %= Guardian->PatrolPoints.Num();
	const AActor* Point = Guardian->PatrolPoints[PatrolIndex];
	if (!Point)
	{
		PatrolIndex++;
		return;
	}

	const float Distance = FVector::Dist2D(Guardian->GetActorLocation(), Point->GetActorLocation());
	if (Distance < 120.f)
	{
		PatrolIndex = (PatrolIndex + 1) % Guardian->PatrolPoints.Num();
		return;
	}

	MoveTowards(Point->GetActorLocation());
}

void AERGuardianController::UpdateSearch(float DeltaSeconds)
{
	SearchElapsed += DeltaSeconds;
	if (FVector::Dist2D(Guardian->GetActorLocation(), LastKnownLocation) > 100.f)
	{
		MoveTowards(LastKnownLocation);
	}
	if (SearchElapsed >= Guardian->SearchTime)
	{
		SetState(EERGuardianState::Patrolling);
	}
}
