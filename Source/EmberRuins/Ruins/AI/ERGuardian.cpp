// EmberRuins - 守護者

#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERTelegraph.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/UI/ERGuardianMark.h"
#include "Components/WidgetComponent.h"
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

	Telegraph = CreateDefaultSubobject<UERTelegraphComponent>(TEXT("Telegraph"));
	Telegraph->SetupAttachment(GetCapsuleComponent());

	HitBox = CreateDefaultSubobject<UCapsuleComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(GetCapsuleComponent());
	HitBox->InitCapsuleSize(48.f, 106.f);
	HitBox->SetRelativeLocation(FVector(0.f, 0.f, 18.f));
	HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HitBox->SetCollisionObjectType(ECC_Pawn);
	HitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Block); // 小石と照準だけに当たる
	HitBox->SetGenerateOverlapEvents(false);
	HitBox->SetCanEverAffectNavigation(false);

	Mark = CreateDefaultSubobject<UWidgetComponent>(TEXT("Mark"));
	Mark->SetupAttachment(GetCapsuleComponent());
	Mark->SetRelativeLocation(FVector(0.f, 0.f, 135.f));
	Mark->SetWidgetSpace(EWidgetSpace::Screen);
	Mark->SetDrawAtDesiredSize(true);
	Mark->SetPivot(FVector2D(0.5f, 1.f));
	Mark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mark->SetWidgetClass(UERGuardianMark::StaticClass());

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
		Part->bReceivesDecals = false; // 攻撃範囲の色が体に映らないように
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
	Hp = MaxHp;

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

	// 攻撃: 予告中は大きく構えて止まり、当たる瞬間に一気に振り抜く
	FRotator ArmGoal(Chase * 45.f + Swing * ArmAmp * (1.f - 0.6f * Chase), 0.f, 0.f);
	FRotator BodyGoal = FRotator::ZeroRotator;
	float TurnSpeed = 12.f;
	const bool bWindup = IsAttacking() && !bCharging;
	const bool bSwing = !IsAttacking() && IsRecovering();
	switch (bWindup || bSwing || bCharging ? LastAttack : EERGuardianAttack::None)
	{
	case EERGuardianAttack::Sweep:
		ArmGoal = bWindup ? FRotator(25.f, 85.f, 0.f) : FRotator(15.f, -80.f, 0.f);
		BodyGoal = FRotator(0.f, bWindup ? 40.f : -35.f, 0.f);
		break;
	case EERGuardianAttack::Slam:
		ArmGoal = FRotator(bWindup ? 150.f : 5.f, 0.f, 0.f);
		BodyGoal = FRotator(bWindup ? 12.f : -22.f, 0.f, 0.f);
		break;
	case EERGuardianAttack::Charge:
		ArmGoal = FRotator(bWindup ? -35.f : 10.f, 0.f, 0.f);
		BodyGoal = FRotator(bWindup ? -8.f : -18.f, bWindup ? 25.f : 0.f, 0.f);
		break;
	default:
		break;
	}
	if (bWindup || bSwing || bCharging)
	{
		TurnSpeed = bWindup ? 14.f : 28.f;
	}
	SwordArmRotation = FMath::RInterpTo(SwordArmRotation, ArmGoal, DeltaSeconds, TurnSpeed);
	BodyRotation = FMath::RInterpTo(BodyRotation, BodyGoal, DeltaSeconds, TurnSpeed);
	ArmR->SetRelativeRotation(SwordArmRotation);
	// 小石が当たったら、当たった向きへのけぞる（攻撃は止まらない）
	Flinch = FMath::Max(0.f, Flinch - DeltaSeconds * 4.f);
	const FVector Push = FRotator(0.f, FlinchYaw, 0.f).Vector() * Flinch;
	Rig->SetRelativeRotation(BodyRotation + FRotator(-Push.X * 14.f, 0.f, Push.Y * 14.f));

	// 体の上下動と、見回すような頭の動き
	WaterSink = FMath::FInterpTo(WaterSink, WaterSources.Num() > 0 ? -WaterSinkDepth : 0.f, DeltaSeconds, 6.f);
	Rig->SetRelativeLocation(Push * 10.f + FVector(0.f, 0.f, WaterSink + FMath::Abs(Swing) * (Speed > 5.f ? 5.f : 0.f) + FMath::Sin(WalkPhase * 0.5f) * 1.5f));
	Head->SetRelativeRotation(FRotator(0.f, FMath::Sin(WalkPhase * 0.35f) * (bWasChasing ? 0.f : 25.f), 0.f));
}

void AERGuardian::ApplySpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = bCharging ? ChargeSpeed : (bChasingNow ? ChaseSpeed : PatrolSpeed) * WaterMult;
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
		// 見つけた直後には突進しない
		NextChargeTime = FMath::Max(NextChargeTime, GetWorld()->GetTimeSeconds() + 1.5);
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

	if (IsBroken())
	{
		// 前のめりに崩れ、床へ沈む
		BreakTime += DeltaSeconds;
		const float Fall = FMath::Square(FMath::Min(BreakTime / 0.9f, 1.f));
		Rig->SetRelativeRotation(BodyRotation + FRotator(-80.f * Fall, 0.f, 12.f * Fall));
		Rig->SetRelativeLocation(FVector(20.f * Fall, 0.f, WaterSink - 150.f * Fall));
		return;
	}
	AnimateBody(DeltaSeconds);
	UpdateAttack(DeltaSeconds);
	UpdateMark();
}

void AERGuardian::UpdateMark()
{
	const AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const AERGuardianController* Brain = Cast<AERGuardianController>(GetController());
	UERGuardianMark* Widget = Cast<UERGuardianMark>(Mark->GetUserWidgetObject());
	const bool bShow = Brain && Widget && Player && !Player->GetHealth()->IsDead();
	Mark->SetVisibility(bShow);
	if (bShow)
	{
		Widget->Refresh(Brain->GetState(), Brain->GetSuspicion(), Hp / MaxHp);
	}
}

bool AERGuardian::IsHeadHeight(float WorldZ) const
{
	return WorldZ >= GetActorLocation().Z + 72.f;
}

void AERGuardian::TakePebbleHit(float Damage, const FVector& HitPoint, const FVector& ThrownFrom)
{
	if (IsBroken())
	{
		return;
	}
	Hp = FMath::Max(0.f, Hp - Damage);
	Flinch = 1.f;
	FlinchYaw = (GetActorLocation() - ThrownFrom).Rotation().Yaw - GetActorRotation().Yaw;
	ERSfx::PlayAt(this, TEXT("SW_Pebble"), HitPoint, 1.3f, 3500.f);
	SpawnDust(HitPoint, 0.12f);
	if (IsBroken())
	{
		BreakApart();
	}
	else if (AERGuardianController* Brain = Cast<AERGuardianController>(GetController()))
	{
		Brain->HitFrom(ThrownFrom);
	}
}

void AERGuardian::BreakApart()
{
	Telegraph->Hide();
	FinishAttack(0.f);
	Mark->SetVisibility(false);
	EyeLight->SetVisibility(false);
	for (UMaterialInstanceDynamic* Mid : EyeMids)
	{
		Mid->SetScalarParameterValue(TEXT("Intensity"), 0.f);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	if (AController* Brain = GetController())
	{
		Brain->Destroy();
	}
	ERSfx::PlayAt(this, TEXT("SW_Crumble"), GetActorLocation(), 1.2f, 3500.f);
	PlayImpact(GetGround(), 0.4f);
	SetLifeSpan(1.1f);
}

float AERGuardian::GetWindup() const
{
	switch (Attack)
	{
	case EERGuardianAttack::Sweep:	return SweepWindup;
	case EERGuardianAttack::Slam:	return SlamWindup;
	default:						return ChargeWindup;
	}
}

float AERGuardian::GetAttackProgress() const
{
	return IsAttacking() ? FMath::Clamp(AttackTime / GetWindup(), 0.f, 1.f) : 0.f;
}

FVector AERGuardian::GetGround() const
{
	return GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void AERGuardian::UpdateAttack(float DeltaSeconds)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->GetHealth()->IsDead())
	{
		if (IsAttacking())
		{
			Telegraph->Hide();
			FinishAttack(0.f);
		}
		return;
	}
	if (!IsAttacking())
	{
		TryStartAttack(Player);
		return;
	}

	// 予告を出したら向きは変えない。範囲の外へ出れば必ず避けられる
	AttackTime += DeltaSeconds;
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), AttackDirection.Rotation(), DeltaSeconds, 14.f));
	Telegraph->SetFill(GetAttackProgress());
	if (AttackTime < GetWindup())
	{
		return;
	}
	if (Attack == EERGuardianAttack::Charge)
	{
		UpdateCharge(DeltaSeconds, Player);
		return;
	}

	// たまりきった: 見えている範囲の中にいれば当たる
	const bool bSlam = Attack == EERGuardianAttack::Slam;
	Telegraph->Strike();
	ERSfx::PlayAt(this, bSlam ? TEXT("SW_Slam") : TEXT("SW_Swing"), GetActorLocation());
	if (bSlam)
	{
		PlayImpact(GetGround() + AttackDirection * 110.f, 0.6f);
	}
	if (Telegraph->Contains(Player->GetActorLocation()) && FMath::Abs(Player->GetActorLocation().Z - GetActorLocation().Z) < 140.f)
	{
		Player->TryTakeHit(ContactDamage, this, GetActorLocation());
	}
	FinishAttack(bSlam ? RecoverTime * 1.6f : RecoverTime);
}

void AERGuardian::TryStartAttack(const AERPlayerCharacter* Player)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Delta = Player->GetActorLocation() - GetActorLocation();
	const float Distance = Delta.Size2D();
	if (!bChasingNow || Now < NextContactTime || FMath::Abs(Delta.Z) > 120.f)
	{
		return;
	}
	const FVector Direction = Delta.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());

	if (Distance <= SweepRange * 0.65f)
	{
		++MeleeCount;
		StartAttack(MeleeCount % 3 == 0 ? EERGuardianAttack::Slam : EERGuardianAttack::Sweep, Direction);
	}
	else if (Now >= NextChargeTime && Distance >= 400.f && Distance <= ChargeDistance * 0.95f && WaterMult >= 1.f)
	{
		// 相手まで遮る物がない時だけ突進する
		const float Length = FindChargeLength(Direction);
		if (Length >= Distance)
		{
			ChargeLength = Length;
			NextChargeTime = Now + ChargeCooldown;
			StartAttack(EERGuardianAttack::Charge, Direction);
		}
	}
}

float AERGuardian::FindChargeLength(const FVector& Direction) const
{
	// 箱の下端を足元から 47 に上げ、越えられる段差は無視する
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardianCharge), false, this);
	Params.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	const FVector From = GetGround() + FVector(0.f, 0.f, 98.f);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, From, From + Direction * ChargeDistance, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(40.f, 40.f, 51.f)), Params))
	{
		return Hit.Distance;
	}
	return ChargeDistance;
}

void AERGuardian::StartAttack(EERGuardianAttack Kind, const FVector& Direction)
{
	Attack = Kind;
	LastAttack = Kind;
	AttackTime = 0.f;
	AttackDirection = Direction;
	const FVector Ground = GetGround();
	switch (Kind)
	{
	case EERGuardianAttack::Sweep:
		Telegraph->ShowFan(Ground, Direction, SweepRange, SweepHalfAngle, UERTelegraphComponent::Danger);
		break;
	case EERGuardianAttack::Slam:
		Telegraph->ShowFan(Ground, Direction, SlamRange, 180.f, UERTelegraphComponent::Danger);
		break;
	default:
		Telegraph->ShowLine(Ground, Direction, ChargeLength, ChargeHalfWidth, UERTelegraphComponent::Danger);
		break;
	}
	ERSfx::PlayAt(this, TEXT("SW_Windup"), GetActorLocation());
}

void AERGuardian::UpdateCharge(float DeltaSeconds, AERPlayerCharacter* Player)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!bCharging)
	{
		bCharging = true;
		bChargeHit = false;
		ChargeTime = 0.f;
		ChargeStart = GetActorLocation();
		// 走っている間は、摩擦で減速しないようにする
		SavedFriction = Move->GroundFriction;
		SavedBraking = Move->BrakingDecelerationWalking;
		Move->GroundFriction = 0.f;
		Move->BrakingDecelerationWalking = 0.f;
		ApplySpeed();
		ERSfx::PlayAt(this, TEXT("SW_Swing"), GetActorLocation());
	}
	else
	{
		ChargeTime += DeltaSeconds;
	}

	// 走り抜ける体に触れたら当たる。赤い帯の外なら当たらない
	const FVector Delta = Player->GetActorLocation() - GetActorLocation();
	if (!bChargeHit && Delta.Size2D() < 130.f && FMath::Abs(Delta.Z) < 140.f && Telegraph->Contains(Player->GetActorLocation()))
	{
		bChargeHit = Player->TryTakeHit(ContactDamage, this, GetActorLocation() - AttackDirection * 100.f);
	}

	const bool bArrived = FVector::Dist2D(ChargeStart, GetActorLocation()) >= ChargeLength - 20.f;
	const bool bBlocked = ChargeTime > 0.1f && GetVelocity().Size2D() < 300.f;
	if (bArrived || bBlocked || ChargeTime > ChargeLength / ChargeSpeed + 0.2f)
	{
		bCharging = false;
		Move->GroundFriction = SavedFriction;
		Move->BrakingDecelerationWalking = SavedBraking;
		Move->Velocity = FVector::ZeroVector;
		ApplySpeed();
		Telegraph->Strike();
		ERSfx::PlayAt(this, TEXT("SW_Slam"), GetActorLocation(), 0.8f);
		PlayImpact(GetGround(), 0.4f);
		FinishAttack(RecoverTime * 1.8f);
		return;
	}
	Move->Velocity = FVector(AttackDirection.X * ChargeSpeed, AttackDirection.Y * ChargeSpeed, Move->Velocity.Z);
}

void AERGuardian::FinishAttack(float Recover)
{
	if (bCharging)
	{
		bCharging = false;
		GetCharacterMovement()->GroundFriction = SavedFriction;
		GetCharacterMovement()->BrakingDecelerationWalking = SavedBraking;
		ApplySpeed();
	}
	Attack = EERGuardianAttack::None;
	const double Now = GetWorld()->GetTimeSeconds();
	RecoverUntil = Now + Recover;
	NextContactTime = Now + FMath::Max(ContactCooldown, Recover + 0.2f);
}

void AERGuardian::SpawnDust(const FVector& Location, float Seconds)
{
	if (UNiagaraSystem* Dust = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/EmberRuins/FX/N_Dust.N_Dust")))
	{
		if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dust, Location))
		{
			FTimerHandle Timer;
			GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Fx, [Fx]() { Fx->Deactivate(); }), Seconds, false);
		}
	}
}

void AERGuardian::PlayImpact(const FVector& Ground, float ShakeStrength)
{
	SpawnDust(Ground, 0.35f);
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	AERPlayerController* PC = Cast<AERPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (PC && Player && FVector::Dist(Player->GetActorLocation(), Ground) < 900.f)
	{
		PC->StartShake(0.25f, ShakeStrength);
	}
}
