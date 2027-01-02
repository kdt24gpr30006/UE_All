// EmberRuins - プレイヤーキャラクター

#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Items/ERPebble.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Core/ERTelegraph.h"
#include "Ruins/AI/ERGuardian.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/PointLightComponent.h"
#include "TimerManager.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"

AERPlayerCharacter::AERPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Health = CreateDefaultSubobject<UERHealthComponent>(TEXT("Health"));
	Inventory = CreateDefaultSubobject<UERInventoryComponent>(TEXT("Inventory"));

	Lantern = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
	Lantern->SetupAttachment(GetCapsuleComponent());
	Lantern->SetRelativeLocation(FVector(-70.f, 60.f, 70.f));
	Lantern->SetLightColor(FLinearColor(1.f, 0.72f, 0.42f));
	Lantern->SetIntensity(900.f);
	Lantern->SetAttenuationRadius(750.f);
	Lantern->SetSourceRadius(12.f);
	Lantern->SetCastShadows(false);

	AimMarker = CreateDefaultSubobject<UERTelegraphComponent>(TEXT("AimMarker"));
	AimMarker->SetupAttachment(GetCapsuleComponent());
	for (int32 i = 0; i < 16; ++i)
	{
		UStaticMeshComponent* Dot = ERShapes::AddPart(this, GetCapsuleComponent(), *FString::Printf(TEXT("AimDot%d"), i), ERShapes::EShape::Sphere,
			FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.05f), nullptr);
		Dot->SetUsingAbsoluteLocation(true);
		Dot->SetVisibility(false);
		AimDots.Add(Dot);
	}
}

void AERPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 足音: 指定が無ければ SW_FootStep_0〜 / SW_WaterStep_0〜 を読む
	auto LoadSteps = [](TArray<TObjectPtr<USoundBase>>& Out, const TCHAR* Prefix)
	{
		if (Out.Num() > 0)
		{
			return;
		}
		for (int32 i = 0; i < 16; ++i) // 連番が途切れたら終わり
		{
			const FString Path = FString::Printf(TEXT("/Game/EmberRuins/Audio/%s%d.%s%d"), Prefix, i, Prefix, i);
			if (!FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/EmberRuins/Audio/%s%d"), Prefix, i)))
			{
				break;
			}
			Out.Add(LoadObject<USoundBase>(nullptr, *Path));
		}
	};
	LoadSteps(FootstepSounds, TEXT("SW_FootStep_"));
	LoadSteps(WaterFootstepSounds, TEXT("SW_WaterStep_"));

	bFootBonesValid = GetMesh()->GetBoneIndex(FootBones[0]) != INDEX_NONE && GetMesh()->GetBoneIndex(FootBones[1]) != INDEX_NONE;

	for (UStaticMeshComponent* Dot : AimDots)
	{
		ERShapes::ApplyGlow(Dot, FLinearColor(0.5f, 0.85f, 1.f), 1.f);
	}
	BaseArmLength = GetCameraBoom()->TargetArmLength;
	BaseSocketOffset = GetCameraBoom()->SocketOffset;

	// 床に出る攻撃範囲の色が、体に映らないようにする
	TArray<UPrimitiveComponent*> BodyParts;
	GetComponents(BodyParts);
	for (UPrimitiveComponent* Part : BodyParts)
	{
		Part->SetReceivesDecals(false);
	}

	// 見た目用の追加メッシュ（頭など）: アニメ BP を持たず、親がスケルタルメッシュなら親のポーズに追従させる
	TArray<USkeletalMeshComponent*> SkelComps;
	GetComponents(SkelComps);
	for (USkeletalMeshComponent* Comp : SkelComps)
	{
		USkeletalMeshComponent* Parent = Cast<USkeletalMeshComponent>(Comp->GetAttachParent());
		if (Comp != GetMesh() && Parent && Parent != GetMesh() && !Comp->GetAnimClass() && !Comp->LeaderPoseComponent.IsValid())
		{
			Comp->SetLeaderPoseComponent(Parent);
		}
	}

	Health->OnDeath.AddDynamic(this, &AERPlayerCharacter::HandleDeath);
	Health->OnHealthChanged.AddDynamic(this, &AERPlayerCharacter::HandleHealthChanged);

	BaseWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	Stamina = MaxStamina;
	MeshBaseLocation = GetMesh()->GetRelativeLocation();
	MeshBaseRot = GetMesh()->GetRelativeRotation().Quaternion();
	if (GetFollowCamera())
	{
		BaseFOV = GetFollowCamera()->FieldOfView;
	}

	// 読み込んだセーブがあれば、1 tick 待ってから位置と体力を復元する
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
		FTransform Saved;
		float SavedHp = 0.f;
		if (Progress && Progress->ConsumePendingRestore(Saved, SavedHp))
		{
			TeleportTo(Saved.GetLocation(), Saved.Rotator());
			if (AController* PC = GetController())
			{
				PC->SetControlRotation(Saved.Rotator());
			}
			Health->SetCurrentHp(SavedHp);
		}
	}));
}

void AERPlayerCharacter::SetWaterSlow(const AActor* Source, float Multiplier)
{
	if (BaseWalkSpeed <= 0.f)
	{
		BaseWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	}

	if (Multiplier < 1.f)
	{
		WaterSources.Add(Source, Multiplier);
	}
	else
	{
		WaterSources.Remove(Source);
	}

	float Mult = 1.f;
	for (const TPair<TWeakObjectPtr<const AActor>, float>& Pair : WaterSources)
	{
		Mult = FMath::Min(Mult, Pair.Value);
	}
	WaterMult = Mult;
	UpdateMoveSpeed();
}

void AERPlayerCharacter::UpdateMoveSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * WaterMult * (bSprinting ? SprintSpeedMultiplier : (bSneaking || bAiming ? SneakSpeedMultiplier : 1.f));
}

void AERPlayerCharacter::UpdateSprint(float DeltaSeconds)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const APlayerController* PC = Cast<APlayerController>(GetController());

	// Shift で走る。スタミナを消費し、0 になると息切れして、ある程度回復するまで走れない
	const bool bWantsSprint = PC && !bEscaping && !bAiming && !Health->IsDead()
		&& (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift) || PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder));
	const bool bMoving = Move->IsMovingOnGround() && (Move->Velocity.SizeSquared2D() > 50.f * 50.f || GetLastMovementInputVector().SizeSquared() > 0.01f);
	bSprinting = bWantsSprint && bMoving && !bExhausted && Stamina > 0.f;

	if (bSprinting)
	{
		Stamina = FMath::Max(0.f, Stamina - StaminaDrainPerSecond * DeltaSeconds);
		RegenWait = StaminaRegenDelay;
		if (Stamina <= 0.f)
		{
			bExhausted = true;
		}
	}
	else
	{
		RegenWait -= DeltaSeconds;
		if (RegenWait <= 0.f)
		{
			Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenPerSecond * DeltaSeconds);
		}
		if (bExhausted && Stamina >= MaxStamina * ExhaustedResumeRatio)
		{
			bExhausted = false;
		}
	}
	UpdateMoveSpeed();

	// ダッシュの動き: 前傾し、走りのアニメを速く再生し、視野を広げる
	SprintBlend = FMath::FInterpTo(SprintBlend, bSprinting ? 1.f : 0.f, DeltaSeconds, 8.f);
	WaterSink = FMath::FInterpTo(WaterSink, IsInWater() ? -WaterSinkDepth : 0.f, DeltaSeconds, 6.f);
	if (!bEscaping && !Health->IsDead())
	{
		GetMesh()->SetRelativeRotation(FRotator(-16.f * SprintBlend, 0.f, 0.f).Quaternion() * MeshBaseRot);
		GetMesh()->SetRelativeLocation(MeshBaseLocation + FVector(0.f, 0.f, WaterSink));
		GetMesh()->GlobalAnimRateScale = 1.f + 0.3f * SprintBlend;
	}
	if (GetFollowCamera() && BaseFOV > 0.f)
	{
		GetFollowCamera()->SetFieldOfView(BaseFOV + 12.f * SprintBlend - 12.f * AimBlend);
	}
}

void AERPlayerCharacter::StartEscapeSequence(const FVector& Target, float Duration)
{
	if (bEscaping)
	{
		return;
	}

	bEscaping = true;
	EscapeTarget = Target;
	EscapeDuration = FMath::Max(Duration, 0.5f);
	EscapeElapsed = 0.f;
	MeshBaseScale = GetMesh()->GetRelativeScale3D();
	SetCanBeDamaged(false);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
		if (PC->PlayerCameraManager)
		{
			// 画面を白い光で満たしていく
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, EscapeDuration, FLinearColor::White, false, true);
		}
	}
}

void AERPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bEscaping)
	{
		EscapeElapsed += DeltaSeconds;

		// 出口へ向かって歩き、視点も出口へ向ける
		FVector ToTarget = EscapeTarget - GetActorLocation();
		ToTarget.Z = 0.f;
		if (ToTarget.SizeSquared() > 30.f * 30.f)
		{
			AddMovementInput(ToTarget.GetSafeNormal(), 0.5f);
		}
		if (AController* PC = GetController())
		{
			const FRotator Goal = ToTarget.Rotation();
			PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), FRotator(-8.f, Goal.Yaw, 0.f), DeltaSeconds, 3.f));
		}

		// 後半で、体が光に溶けるように小さくなって消える
		const float Alpha = FMath::Clamp((EscapeElapsed / EscapeDuration - 0.5f) / 0.45f, 0.f, 1.f);
		// 大きさ 0 は髪の計算が壊れるので、ごく小さくなったら隠す
		const float Shrink = 1.f - Alpha * Alpha;
		GetMesh()->SetRelativeScale3D(MeshBaseScale * FMath::Max(Shrink, 0.05f));
		if (Shrink <= 0.05f)
		{
			SetActorHiddenInGame(true);
		}
	}

	UpdateSneak();
	UpdateAim(DeltaSeconds);
	UpdateSprint(DeltaSeconds);
	UpdateHurtEffects(DeltaSeconds);

	// 地上を歩いている間だけ足音を鳴らす
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bWalking = Move->IsMovingOnGround() && Move->Velocity.SizeSquared2D() > 40.f * 40.f && !Health->IsDead();
	UpdateFootsteps(DeltaSeconds, bWalking);
}

void AERPlayerCharacter::PlayFootstep()
{
	TArray<TObjectPtr<USoundBase>>& Sounds = IsInWater() && WaterFootstepSounds.Num() > 0 ? WaterFootstepSounds : FootstepSounds;
	if (Sounds.Num() == 0)
	{
		return;
	}

	// 同じ音が続かないように選ぶ
	int32 Index = FMath::RandRange(0, Sounds.Num() - 1);
	if (Sounds.Num() > 1 && Index == LastFootstepIndex)
	{
		Index = (Index + 1 + FMath::RandRange(0, Sounds.Num() - 2)) % Sounds.Num();
	}
	LastFootstepIndex = Index;
	LastAnyStepTime = GetWorld()->GetTimeSeconds();

	const float Volume = (bSprinting ? SprintFootstepVolume : (bSneaking ? 0.3f : 1.f)) * FMath::FRandRange(0.9f, 1.05f);
	UGameplayStatics::PlaySoundAtLocation(this, Sounds[Index], GetActorLocation() - FVector(0.f, 0.f, 80.f), Volume);
}

void AERPlayerCharacter::UpdateFootsteps(float DeltaSeconds, bool bWalking)
{
	if (!bWalking)
	{
		FootstepTimer = 0.f;
		// 止まっている間は「着地済み」にしておき、歩き出しの 1 歩目を正しく数える
		bFootDown[0] = bFootDown[1] = true;
		bFootRangeReset = true;
		LastAnyStepTime = GetWorld()->GetTimeSeconds();
		return;
	}

	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (!bFootBonesValid)
	{
		// 足のボーンがない骨格なら、一定間隔で鳴らす
		FootstepTimer -= DeltaSeconds;
		if (FootstepTimer <= 0.f)
		{
			FootstepTimer = FootstepInterval * (IsInWater() ? 1.4f : 1.f);
			PlayFootstep();
		}
		return;
	}

	// 足首が床に近づいた瞬間 = 足が着いた瞬間。左右それぞれで検出する
	const double Now = GetWorld()->GetTimeSeconds();
	const float FloorZ = SkelMesh->GetComponentLocation().Z;
	for (int32 Foot = 0; Foot < 2; ++Foot)
	{
		const float Height = SkelMesh->GetBoneLocation(FootBones[Foot], EBoneSpaces::WorldSpace).Z - FloorZ;
		if (bFootRangeReset)
		{
			FootMin[Foot] = FootMax[Foot] = Height;
			bFootDown[Foot] = true;
		}
		// 直近の足首の高さの最小・最大を追う（歩く速さが変わっても追従する）
		FootMin[Foot] = FMath::Min(Height, FootMin[Foot] + 8.f * DeltaSeconds);
		FootMax[Foot] = FMath::Max(Height, FootMax[Foot] - 8.f * DeltaSeconds);
		const float Range = FootMax[Foot] - FootMin[Foot];
		if (Range < 4.f)
		{
			continue;
		}

		if (bFootDown[Foot])
		{
			if (Height > FootMin[Foot] + Range * 0.6f)
			{
				bFootDown[Foot] = false;
			}
		}
		else if (Height < FootMin[Foot] + Range * 0.25f && Now - LastStepTime[Foot] > 0.12)
		{
			bFootDown[Foot] = true;
			LastStepTime[Foot] = Now;
			UE_LOG(LogTemp, Verbose, TEXT("ERFootstep foot=%d h=%.1f range=%.1f"), Foot, Height, Range);
			PlayFootstep();
		}
	}
	bFootRangeReset = false;

	// 検出に失敗しても足音が途切れないように、長く鳴っていなければ補う
	if (Now - LastAnyStepTime > 0.9)
	{
		PlayFootstep();
	}
}

void AERPlayerCharacter::ShowMessage(const FText& Message, float Duration)
{
	if (AERPlayerController* PC = Cast<AERPlayerController>(GetController()))
	{
		PC->ShowMessage(Message, Duration);
	}
}

void AERPlayerCharacter::UpdateSneak()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || bEscaping || Health->IsDead())
	{
		bSneaking = false;
		return;
	}
	// C で切り替え。走り出したら自動で解除する
	if (PC->WasInputKeyJustPressed(EKeys::C) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
	{
		ERSneak();
	}
	if (bSprinting)
	{
		bSneaking = false;
	}

	// Q / 右クリック / R1: 押している間は狙い、離すと投げる。走るキーで取り消す
	auto IsAimDown = [PC]() { return PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::RightMouseButton) || PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder); };
	if (PC->WasInputKeyJustPressed(EKeys::Q) || PC->WasInputKeyJustPressed(EKeys::RightMouseButton) || PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder))
	{
		ERAim();
		bAimByKey = bAiming;
	}
	else if (bAiming && (PC->WasInputKeyJustPressed(EKeys::LeftShift) || PC->WasInputKeyJustPressed(EKeys::RightShift) || PC->WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder)))
	{
		CancelAim();
	}
	else if (bAiming && bAimByKey && !IsAimDown())
	{
		ERThrow();
	}
}

void AERPlayerCharacter::ERSneak()
{
	bSneaking = !bSneaking;
}

bool AERPlayerCharacter::IsPebbleReady() const
{
	return GetWorld()->GetTimeSeconds() >= PebbleReadyTime;
}

void AERPlayerCharacter::ERAim()
{
	if (bAiming || !IsPebbleReady() || bEscaping || Health->IsDead() || !GetController())
	{
		return;
	}
	bAiming = true;
	bAimByKey = false;
	// 構えている間は、狙う方向へ体を向ける
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
}

void AERPlayerCharacter::CancelAim()
{
	if (!bAiming)
	{
		return;
	}
	bAiming = false;
	bAimHeard = false;
	bAimOnGuardian = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	AimMarker->Hide();
	for (UStaticMeshComponent* Dot : AimDots)
	{
		Dot->SetVisibility(false);
	}
}

FVector AERPlayerCharacter::SolveThrow(FVector& OutStart) const
{
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	OutStart = GetActorLocation() + Yaw.RotateVector(FVector(20.f, 28.f, 62.f));

	// 画面の中央が指している場所（自分より手前にある物は無視する）
	FVector Eye = OutStart;
	FRotator View = GetControlRotation();
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->GetPlayerViewPoint(Eye, View);
	}
	const FVector Look = View.Vector();
	const FVector From = Eye + Look * FMath::Max(0.0, FVector::DotProduct(GetActorLocation() - Eye, Look));
	FVector Target = From + Look * 3000.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ERAim), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, Target, ECC_Camera, Params))
	{
		Target = Hit.ImpactPoint;
	}

	// 決まった速さで Target を通る、低い方の投げ上げ角を求める。届かなければ一番遠くへ飛ぶ角度にする
	const FVector Delta = Target - OutStart;
	const double Flat = FMath::Max(Delta.Size2D(), 1.0);
	const double G = FMath::Abs(GetWorld()->GetGravityZ());
	const double V2 = FMath::Square((double)PebbleSpeed);
	const double Root = V2 * V2 - G * (G * Flat * Flat + 2.0 * Delta.Z * V2);
	const double Angle = Root >= 0.0 ? FMath::Atan2(V2 - FMath::Sqrt(Root), G * Flat) : UE_DOUBLE_PI * 0.25;
	return (Delta.GetSafeNormal2D() * FMath::Cos(Angle) + FVector::UpVector * FMath::Sin(Angle)) * PebbleSpeed;
}

void AERPlayerCharacter::UpdateAim(float DeltaSeconds)
{
	if (bAiming && (bEscaping || Health->IsDead()))
	{
		CancelAim();
	}

	// 肩越しの視点へ寄せる
	AimBlend = FMath::FInterpTo(AimBlend, bAiming ? 1.f : 0.f, DeltaSeconds, 12.f);
	GetCameraBoom()->TargetArmLength = FMath::Lerp(BaseArmLength, BaseArmLength * 0.55f, AimBlend);
	GetCameraBoom()->SocketOffset = BaseSocketOffset + FVector(0.f, 65.f, 45.f) * AimBlend;
	if (!bAiming)
	{
		return;
	}

	AimVelocity = SolveThrow(AimStart);

	// 実際の小石と同じ大きさ、同じ当たり方で軌道を調べる
	FPredictProjectilePathParams Params(8.f, AimStart, AimVelocity, 3.f, ECC_Camera, this);
	Params.SimFrequency = 30.f;
	FPredictProjectilePathResult Path;
	const bool bHit = UGameplayStatics::PredictProjectilePath(this, Params, Path);
	AimLanding = bHit ? Path.HitResult.ImpactPoint : Path.LastTraceDestination.Location;

	bAimOnGuardian = bHit && Cast<AERGuardian>(Path.HitResult.GetActor()) != nullptr;

	// 体に当たるなら赤、落とした音が届く守護者がいれば橙にする
	const float Radius = GetDefault<AERPebble>()->NoiseRadius;
	bAimHeard = false;
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		bAimHeard |= !It->IsBroken() && FVector::Dist(It->GetActorLocation(), AimLanding) <= Radius;
	}
	const FLinearColor Color = bAimOnGuardian ? FLinearColor(1.f, 0.06f, 0.03f) : bAimHeard ? FLinearColor(1.f, 0.45f, 0.05f) : FLinearColor(0.15f, 0.6f, 1.f);

	const int32 Points = Path.PathData.Num();
	for (int32 i = 0; i < AimDots.Num(); ++i)
	{
		// 軌道の全体に、点を均等に並べる
		const float At = Points > 1 ? (i + 1.f) / AimDots.Num() * (Points - 1) : 0.f;
		const int32 Index = FMath::FloorToInt32(At);
		AimDots[i]->SetVisibility(Points > 1);
		if (Points > 1)
		{
			const FVector A = Path.PathData[Index].Location;
			const FVector B = Path.PathData[FMath::Min(Index + 1, Points - 1)].Location;
			AimDots[i]->SetWorldLocation(FMath::Lerp(A, B, At - Index));
		}
		if (UMaterialInstanceDynamic* DotMid = Cast<UMaterialInstanceDynamic>(AimDots[i]->GetMaterial(0)))
		{
			DotMid->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	if (bHit && !bAimOnGuardian && Path.HitResult.ImpactNormal.Z > 0.6f)
	{
		AimMarker->ShowFan(AimLanding, FVector::ForwardVector, 55.f, 180.f, Color);
		AimMarker->SetFill(1.f);
	}
	else
	{
		AimMarker->Hide();
	}
}

void AERPlayerCharacter::ERThrow()
{
	if (!bAiming)
	{
		return;
	}
	const FVector Velocity = SolveThrow(AimStart);
	const FVector From = AimStart;
	CancelAim();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AERPebble* Pebble = GetWorld()->SpawnActor<AERPebble>(From, Velocity.Rotation(), Params))
	{
		Pebble->Throw(Velocity);
		PebbleReadyTime = GetWorld()->GetTimeSeconds() + PebbleCooldown;
		ERSfx::Play(this, TEXT("SW_Swing"), 0.35f);
	}
}

float AERPlayerCharacter::GetNoiseRadius() const
{
	if (bSneaking || bEscaping || Health->IsDead() || !GetCharacterMovement()->IsMovingOnGround()
		|| GetVelocity().SizeSquared2D() < FMath::Square(100.f))
	{
		return 0.f;
	}
	// 水音は、普通の足音より遠くまで届く
	return (bSprinting ? SprintNoiseRadius : WalkNoiseRadius) * (IsInWater() ? 1.3f : 1.f);
}

bool AERPlayerCharacter::TryTakeHit(float Damage, AActor* Source, const FVector& From)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Health->IsDead() || bEscaping || Now < HitInvulnerableUntil)
	{
		return false;
	}
	HitInvulnerableUntil = Now + HitInvulnerableTime;
	UGameplayStatics::ApplyDamage(this, Damage, nullptr, Source, nullptr);

	if (!Health->IsDead())
	{
		const FVector Away = (GetActorLocation() - From).GetSafeNormal2D();
		LaunchCharacter(Away * 450.f + FVector(0.f, 0.f, 180.f), true, true);
		CancelAim();

		// 当たった瞬間を一瞬止める（タイマーも遅くなるので、その分を掛ける）
		constexpr float StopScale = 0.05f;
		UGameplayStatics::SetGlobalTimeDilation(this, StopScale);
		FTimerHandle StopTimer;
		GetWorldTimerManager().SetTimer(StopTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { UGameplayStatics::SetGlobalTimeDilation(this, 1.f); }), 0.08f * StopScale, false);
	}
	return true;
}

void AERPlayerCharacter::HandleHealthChanged(float CurrentHp, float MaxHp)
{
	const float Lost = LastHp - CurrentHp;
	LastHp = CurrentHp;
	if (Lost >= 5.f)
	{
		// まとまったダメージ: 赤い閃光、揺れ、音
		HurtFlash = 1.f;
		ERSfx::Play(this, TEXT("SW_Hurt"));
		if (AERPlayerController* PC = Cast<AERPlayerController>(GetController()))
		{
			PC->StartShake(0.3f, 0.8f);
		}
	}
	else if (Lost > 0.f)
	{
		// 炎などの継続ダメージ: 受けている間、薄く赤くする
		HurtFlash = FMath::Max(HurtFlash, 0.45f);
	}
}

void AERPlayerCharacter::UpdateHurtEffects(float DeltaSeconds)
{
	HurtFlash = FMath::FInterpConstantTo(HurtFlash, 0.f, DeltaSeconds, 1.8f);

	// 体力が 3 割以下なら、心音に合わせて画面の縁を脈打たせる
	float Amount = HurtFlash;
	const float Ratio = Health->GetHpRatio();
	if (!Health->IsDead() && !bEscaping && Ratio <= 0.3f)
	{
		const float Interval = FMath::Lerp(0.65f, 1.05f, Ratio / 0.3f);
		HeartbeatWait -= DeltaSeconds;
		if (HeartbeatWait <= 0.f)
		{
			HeartbeatWait = Interval;
			ERSfx::Play(this, TEXT("SW_Heartbeat"), 0.8f);
		}
		Amount = FMath::Max(Amount, 0.2f + 0.3f * FMath::Clamp(HeartbeatWait / Interval, 0.f, 1.f));
	}
	else
	{
		HeartbeatWait = 0.f;
	}

	if (UCameraComponent* Camera = GetFollowCamera())
	{
		// 効果がない間は上書きを切り、レベル側の画面設定をそのまま使う
		FPostProcessSettings& Post = Camera->PostProcessSettings;
		const bool bActive = Amount > 0.01f;
		Post.bOverride_VignetteIntensity = bActive;
		Post.bOverride_SceneColorTint = bActive;
		Post.VignetteIntensity = 0.4f + 0.5f * Amount;
		Post.SceneColorTint = FMath::Lerp(FLinearColor::White, FLinearColor(1.f, 0.55f, 0.5f), Amount);
	}
}

void AERPlayerCharacter::HandleDeath()
{
	// 操作を止め、倒れる（ラグドール）
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);

	OnDiedBP();

	if (AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>())
	{
		GameMode->NotifyPlayerDied();
	}
}

void AERPlayerCharacter::ERTeleport(float X, float Y, float Z)
{
	TeleportTo(FVector(X, Y, Z), GetActorRotation());
}

void AERPlayerCharacter::ERSetHp(float NewHp)
{
	Health->SetCurrentHp(NewHp);
}

void AERPlayerCharacter::ERDeleteSave()
{
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		Progress->DeleteSave();
	}
}
