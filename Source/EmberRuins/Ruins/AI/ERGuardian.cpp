// EmberRuins - 守護者

#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Components/PointLightComponent.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AERGuardian::AERGuardian()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AERGuardianController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;

	EyeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EyeLight"));
	EyeLight->SetupAttachment(GetCapsuleComponent());
	EyeLight->SetRelativeLocation(FVector(30.f, 0.f, 60.f));
	EyeLight->SetLightColor(FLinearColor(1.f, 0.1f, 0.05f));
	EyeLight->SetIntensity(1500.f);
	EyeLight->SetAttenuationRadius(450.f);
	EyeLight->SetCastShadows(false);
	EyeLight->SetVisibility(false);

	// 石像兵: 元のメッシュは隠し、基本形で胴・頭・手足を組む（足元はカプセルの下端 -88）
	GetMesh()->SetVisibility(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	using ERShapes::EShape;
	USceneComponent* Root = GetCapsuleComponent();
	Rig = CreateDefaultSubobject<USceneComponent>(TEXT("Rig"));
	Rig->SetupAttachment(Root);
	auto MakePivot = [this](const TCHAR* Name, const FVector& Loc)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(Name);
		Pivot->SetupAttachment(Rig);
		Pivot->SetRelativeLocation(Loc);
		return Pivot;
	};
	LegL = MakePivot(TEXT("LegL"), FVector(0.f, -20.f, -10.f));
	LegR = MakePivot(TEXT("LegR"), FVector(0.f, 20.f, -10.f));
	ArmL = MakePivot(TEXT("ArmL"), FVector(0.f, -52.f, 70.f));
	ArmR = MakePivot(TEXT("ArmR"), FVector(0.f, 52.f, 70.f));
	Head = MakePivot(TEXT("HeadPivot"), FVector(8.f, 0.f, 82.f));

	// 鎧をまとった石の兵士。右手に剣、左手に盾を持つ
	UMaterialInterface* Stone = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_Statue.MI_Statue"));
	auto AddMesh = [this, Stone](USceneComponent* Parent, const TCHAR* Name, const TCHAR* MeshName, const FVector& Loc = FVector::ZeroVector)
	{
		UStaticMeshComponent* Part = ERShapes::AddPart(this, Parent, Name, EShape::Cube, Loc, FRotator::ZeroRotator, FVector::OneVector, nullptr);
		const FString Path = FString::Printf(TEXT("/Game/EmberRuins/Meshes/%s.%s"), MeshName, MeshName);
		Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
		Part->SetMaterial(0, Stone);
		Part->SetCastShadow(true);
		return Part;
	};
	AddMesh(Rig, TEXT("TorsoMesh"), TEXT("SM_Guard_Torso"));
	AddMesh(Head, TEXT("HelmetMesh"), TEXT("SM_Guard_Head"));
	AddMesh(ArmL, TEXT("ArmLeftMesh"), TEXT("SM_Guard_Arm"));
	AddMesh(ArmR, TEXT("ArmRightMesh"), TEXT("SM_Guard_Arm"));
	AddMesh(LegL, TEXT("LegLeftMesh"), TEXT("SM_Guard_Leg"));
	AddMesh(LegR, TEXT("LegRightMesh"), TEXT("SM_Guard_Leg"));
	AddMesh(ArmR, TEXT("SwordMesh"), TEXT("SM_Guard_Sword"), FVector(4.f, 0.f, -80.f));
	AddMesh(ArmL, TEXT("ShieldMesh"), TEXT("SM_Guard_Shield"), FVector(0.f, -18.f, -56.f));
	EyeParts.Add(ERShapes::AddPart(this, Head, TEXT("EyeL"), EShape::Sphere, FVector(22.f, -10.f, 20.f), FRotator::ZeroRotator, FVector(0.1f, 0.1f, 0.1f), nullptr));
	EyeParts.Add(ERShapes::AddPart(this, Head, TEXT("EyeR"), EShape::Sphere, FVector(22.f, 10.f, 20.f), FRotator::ZeroRotator, FVector(0.1f, 0.1f, 0.1f), nullptr));
	EyeParts.Add(ERShapes::AddPart(this, Rig, TEXT("Core"), EShape::Sphere, FVector(30.f, 0.f, 45.f), FRotator::ZeroRotator, FVector(0.2f, 0.2f, 0.2f), nullptr));
}

void AERGuardian::BeginPlay()
{
	Super::BeginPlay();

	// 目と胸の核を、赤く光らせる（追跡中は強くする）
	for (UStaticMeshComponent* Part : EyeParts)
	{
		UMaterialInterface* Base = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/M_ER_Glow.M_ER_Glow"));
		if (UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Part))
		{
			Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.12f, 0.05f));
			Mid->SetScalarParameterValue(TEXT("Intensity"), 5.f);
			Part->SetMaterial(0, Mid);
			EyeMids.Add(Mid);
		}
	}
}

void AERGuardian::AnimateBody(float DeltaSeconds)
{
	if (!Rig)
	{
		return;
	}

	const float Speed = GetVelocity().Size2D();
	const float Alpha = FMath::Clamp(Speed / FMath::Max(ChaseSpeed, 1.f), 0.f, 1.f);
	WalkPhase += DeltaSeconds * (3.f + Speed * 0.022f);

	const float Swing = FMath::Sin(WalkPhase);
	const float LegAmp = Speed > 5.f ? FMath::Lerp(18.f, 45.f, Alpha) : 0.f;
	LegL->SetRelativeRotation(FRotator(Swing * LegAmp, 0.f, 0.f));
	LegR->SetRelativeRotation(FRotator(-Swing * LegAmp, 0.f, 0.f));

	// 追跡中は盾を構え、巡回中は腕を振る
	const float Chase = bWasChasing ? 1.f : 0.f;
	const float ArmAmp = Speed > 5.f ? 28.f : 4.f;
	ArmL->SetRelativeRotation(FRotator(Chase * 35.f - Swing * ArmAmp * (1.f - 0.6f * Chase), 0.f, 0.f));

	// 剣の腕: 一瞬で振りかぶり、斬る時は一気に振り下ろす
	float ArmGoal = Chase * 45.f + Swing * ArmAmp * (1.f - 0.6f * Chase);
	float ArmSpeed = 12.f;
	if (IsAttacking())
	{
		ArmGoal = 150.f;
		ArmSpeed = 22.f;
	}
	else if (IsRecovering())
	{
		ArmGoal = 15.f;
		ArmSpeed = 30.f;
	}
	SwordArmPitch = FMath::FInterpTo(SwordArmPitch, ArmGoal, DeltaSeconds, ArmSpeed);
	ArmR->SetRelativeRotation(FRotator(SwordArmPitch, 0.f, 0.f));

	// 体の上下動と、見回すような頭の動き
	WaterSink = FMath::FInterpTo(WaterSink, WaterSources.Num() > 0 ? -WaterSinkDepth : 0.f, DeltaSeconds, 6.f);
	Rig->SetRelativeLocation(FVector(0.f, 0.f, WaterSink + FMath::Abs(Swing) * (Speed > 5.f ? 5.f : 0.f) + FMath::Sin(WalkPhase * 0.5f) * 1.5f));
	Head->SetRelativeRotation(FRotator(0.f, FMath::Sin(WalkPhase * 0.35f) * (bWasChasing ? 0.f : 25.f), 0.f));
}

void AERGuardian::ApplySpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = (bChasingNow ? ChaseSpeed : PatrolSpeed) * WaterMult;
}

void AERGuardian::SetWaterSlow(const AActor* Source, float Multiplier)
{
	if (Multiplier < 1.f)
	{
		WaterSources.Add(Source, Multiplier);
	}
	else
	{
		WaterSources.Remove(Source);
	}

	WaterMult = 1.f;
	for (const TPair<TWeakObjectPtr<const AActor>, float>& Pair : WaterSources)
	{
		WaterMult = FMath::Min(WaterMult, Pair.Value);
	}
	ApplySpeed();
}

bool AERGuardian::IsRecovering() const
{
	return GetWorld()->GetTimeSeconds() < RecoverUntil;
}

void AERGuardian::SetChasing(bool bChasing)
{
	bChasingNow = bChasing;
	ApplySpeed();
	EyeLight->SetVisibility(bChasing);
	for (UMaterialInstanceDynamic* Mid : EyeMids)
	{
		Mid->SetScalarParameterValue(TEXT("Intensity"), bChasing ? 30.f : 5.f);
	}

	if (bChasing && !bWasChasing)
	{
		// 見つかった瞬間: 画面を揺らして音を鳴らす
		if (AERPlayerController* PlayerCtrl = Cast<AERPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerCtrl->StartShake(0.35f, 0.35f);
			ERSfx::Play(this, TEXT("SW_Alert"));
		}
	}
	bWasChasing = bChasing;
}

void AERGuardian::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimateBody(DeltaSeconds);

	UpdateAttack(DeltaSeconds);
}

void AERGuardian::UpdateAttack(float DeltaSeconds)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->GetHealth()->IsDead())
	{
		AttackTime = -1.f;
		return;
	}

	// イベントに頼らず、距離で毎フレーム判定する
	const float Reach = GetCapsuleComponent()->GetScaledCapsuleRadius()
		+ Player->GetCapsuleComponent()->GetScaledCapsuleRadius() + 60.f;
	const FVector Delta = Player->GetActorLocation() - GetActorLocation();
	const bool bSameHeight = FMath::Abs(Delta.Z) < 120.f;
	const double Now = GetWorld()->GetTimeSeconds();

	if (!IsAttacking())
	{
		if (Now >= NextContactTime && bSameHeight && Delta.Size2D() <= Reach)
		{
			AttackTime = 0.f;
			ERSfx::PlayAt(this, TEXT("SW_Swing"), GetActorLocation(), 0.9f);
		}
		return;
	}

	// 振りかぶっている間は、相手の方を向き続ける
	AttackTime += DeltaSeconds;
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Delta.Rotation().Yaw, 0.f), DeltaSeconds, 6.f));
	if (AttackTime < WindupTime)
	{
		return;
	}

	// 斬る: まだ届く所にいれば当たる。外れても隙はできる
	AttackTime = -1.f;
	NextContactTime = Now + ContactCooldown;
	RecoverUntil = Now + RecoverTime;
	if (bSameHeight && Delta.Size2D() <= Reach + 25.f)
	{
		Player->TryTakeHit(ContactDamage, this, GetActorLocation());
	}
}
