// EmberRuins - 守護者の頭脳

#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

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

	// 罠や取得物の範囲（OverlapOnlyPawn）は Visibility を遮ってしまうため、視線と音は Camera で調べる
	const FVector Eye = Guardian->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector Target = Player->GetActorLocation() + FVector(0.f, 0.f, 70.f);
	const FVector ToPlayer = Target - Eye;
	const float Distance = ToPlayer.Size();

	// 忍び足の相手には気づきにくい（追跡中は変わらない）
	const float Stealth = Player->IsSneaking() && State != EERGuardianState::Chasing ? 0.6f : 1.f;
	if (Distance > Guardian->SightRange * Stealth)
	{
		return false;
	}

	// 近くにいれば、視野の外でも気づく。それ以外は視野の角度の中だけ
	if (Distance > Guardian->NoticeRadius * Stealth)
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
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Camera, Params))
	{
		return true;
	}
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Player->GetActorLocation() + FVector(0.f, 0.f, 10.f), ECC_Camera, Params);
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
	SearchTravel = 0.f;
	LostSightTime = 0.f;
	Suspicion = State == EERGuardianState::Chasing ? 1.f : 0.f;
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

	// 斬りかかっている間と、その直後は動かない
	if (Guardian->IsAttacking() || Guardian->IsRecovering())
	{
		StopMovement();
		return;
	}

	switch (State)
	{
	case EERGuardianState::Patrolling:
		if (UpdateSuspicion(Player, bSees, DeltaSeconds))
		{
			SetState(EERGuardianState::Chasing);
			break;
		}
		if (bSees)
		{
			// 何かに気づいた: 立ち止まって、相手の方を向く
			StopMovement();
			const FRotator Goal(0.f, (Player->GetActorLocation() - Guardian->GetActorLocation()).Rotation().Yaw, 0.f);
			Guardian->SetActorRotation(FMath::RInterpTo(Guardian->GetActorRotation(), Goal, DeltaSeconds, 4.f));
			break;
		}
		if (CanHear(Player))
		{
			Investigate(Player->GetActorLocation());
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
			SteerTowards(LastKnownLocation, 5.f);
		}
		else
		{
			// 見えなくなっても、1.5 秒は最後に見た場所へ向かって追い続ける
			LostSightTime += DeltaSeconds;
			if (LostSightTime < 1.5f)
			{
				SteerTowards(LastKnownLocation, 60.f);
				break;
			}
			// 見失った: 最後に見た場所へ向かって探す
			SetState(EERGuardianState::Searching);
			SteerTowards(LastKnownLocation, 60.f);
		}
		break;

	case EERGuardianState::Searching:
		if (UpdateSuspicion(Player, bSees, DeltaSeconds))
		{
			SetState(EERGuardianState::Chasing);
			break;
		}
		if (bSees || CanHear(Player))
		{
			// 探す場所を、新しく気配のした所へ移す
			LastKnownLocation = Player->GetActorLocation();
			SearchElapsed = 0.f;
			SearchTravel = 0.f;
		}
		UpdateSearch(DeltaSeconds);
		break;
	}
}

void AERGuardianController::SteerTowards(const FVector& Goal, float StopDistance)
{
	FVector Direction = Goal - Guardian->GetActorLocation();
	Direction.Z = 0.f;
	const float Distance = Direction.Size();
	if (Distance <= StopDistance)
	{
		return;
	}
	Direction /= Distance;
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();
	SteerHold -= DeltaSeconds;

	// 避けた先が行き止まりなら、反対側から回り直す
	StuckTime = Guardian->GetVelocity().SizeSquared2D() < FMath::Square(80.f) ? StuckTime + DeltaSeconds : 0.f;
	if (StuckTime > 0.5f)
	{
		StuckTime = 0.f;
		SteerSide = -SteerSide;
		SteerHold = 2.f;
	}

	// 体より少し細い箱を進行方向へ飛ばし、ぶつからない向きを探す。
	// 箱の下端は足元から 47: 越えられる段差（45 まで）は無視し、柱の台座（50）は避ける
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardianSteer), false, Guardian);
	Params.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	const FVector From = Guardian->GetActorLocation() + FVector(0.f, 0.f, 98.f - Guardian->GetSimpleCollisionHalfHeight());
	const float Look = FMath::Min(Distance, 220.f);
	auto IsClear = [&](const FVector& Dir)
	{
		FHitResult Hit;
		return !GetWorld()->SweepSingleByChannel(Hit, From, From + Dir * Look, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(32.f, 32.f, 51.f)), Params);
	};

	if (IsClear(Direction))
	{
		Guardian->AddMovementInput(Direction);
		return;
	}
	for (float Angle = 25.f; Angle <= 125.f; Angle += 25.f)
	{
		// 避け始めた側を優先し、しばらくはその側だけを試す
		for (const float Side : { SteerSide, -SteerSide })
		{
			if (Side != SteerSide && SteerHold > 0.f)
			{
				continue;
			}
			const FVector Candidate = Direction.RotateAngleAxis(Angle * Side, FVector::UpVector);
			if (IsClear(Candidate))
			{
				SteerSide = Side;
				SteerHold = FMath::Max(SteerHold, 1.f);
				Guardian->AddMovementInput(Candidate);
				return;
			}
		}
	}
	// どの向きも塞がっている: 次は反対側から試す
	SteerSide = -SteerSide;
	SteerHold = 0.f;
	Guardian->AddMovementInput(Direction);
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

	SteerTowards(Point->GetActorLocation(), 60.f);
}

void AERGuardianController::UpdateSearch(float DeltaSeconds)
{
	if (FVector::Dist2D(Guardian->GetActorLocation(), LastKnownLocation) > 100.f && SearchTravel < 8.f)
	{
		SearchTravel += DeltaSeconds;
		SteerTowards(LastKnownLocation, 60.f);
		return;
	}
	// 着いたら、その場で左右を見回す
	StopMovement();
	SearchElapsed += DeltaSeconds;
	Guardian->AddActorWorldRotation(FRotator(0.f, FMath::Cos(SearchElapsed * 2.f) * 100.f * DeltaSeconds, 0.f));
	if (SearchElapsed >= Guardian->SearchTime)
	{
		SetState(EERGuardianState::Patrolling);
	}
}

bool AERGuardianController::UpdateSuspicion(const AERPlayerCharacter* Player, bool bSees, float DeltaSeconds)
{
	if (!bSees)
	{
		Suspicion = FMath::Max(0.f, Suspicion - 0.5f * DeltaSeconds);
		return false;
	}
	const float Distance = FVector::Dist(Guardian->GetActorLocation(), Player->GetActorLocation());
	const float Far = FMath::GetRangePct(Guardian->NoticeRadius, FMath::Max(Guardian->SightRange, Guardian->NoticeRadius + 1.f), Distance);
	float FillTime = FMath::Lerp(0.25f, FMath::Max(Guardian->NoticeTime, 0.25f), FMath::Clamp(Far, 0.f, 1.f));
	if (Player->IsSneaking())
	{
		FillTime *= 1.6f;
	}
	Suspicion = FMath::Min(1.f, Suspicion + DeltaSeconds / FillTime);
	return Suspicion >= 1.f;
}

bool AERGuardianController::CanHear(const AERPlayerCharacter* Player) const
{
	const float Radius = Player->GetNoiseRadius();
	const FVector Ear = Guardian->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const float Distance = FVector::Dist(Ear, Player->GetActorLocation());
	if (Radius <= 0.f || Distance > Radius)
	{
		return false;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardianHearing), false, Guardian);
	Params.AddIgnoredActor(Player);
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, Ear, Player->GetActorLocation(), ECC_Camera, Params);
	return !bWall || Distance <= Radius * 0.5f;
}

void AERGuardianController::HearNoise(const FVector& Location, float Radius)
{
	if (Guardian && State != EERGuardianState::Chasing && FVector::Dist(Guardian->GetActorLocation(), Location) <= Radius)
	{
		Investigate(Location);
	}
}

void AERGuardianController::HitFrom(const FVector& Location)
{
	if (State == EERGuardianState::Chasing)
	{
		LastKnownLocation = Location;
	}
	else
	{
		Investigate(Location);
	}
}

void AERGuardianController::Investigate(const FVector& Location)
{
	SetState(EERGuardianState::Searching);
	LastKnownLocation = Location;
	ERSfx::PlayAt(this, TEXT("SW_Suspicion"), Guardian->GetActorLocation(), 0.8f, 2500.f);
}
