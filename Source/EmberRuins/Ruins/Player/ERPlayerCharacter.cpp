// EmberRuins - プレイヤーキャラクター

#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "TimerManager.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AERPlayerCharacter::AERPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Health = CreateDefaultSubobject<UERHealthComponent>(TEXT("Health"));
	Inventory = CreateDefaultSubobject<UERInventoryComponent>(TEXT("Inventory"));
}

void AERPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDeath.AddDynamic(this, &AERPlayerCharacter::HandleDeath);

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
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * Mult;
}

void AERPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 地上を歩いている間だけ足音を鳴らす
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bWalking = Move->IsMovingOnGround() && Move->Velocity.SizeSquared2D() > 40.f * 40.f && !Health->IsDead();
	if (!bWalking)
	{
		FootstepTimer = 0.f;
		return;
	}

	const bool bWater = IsInWater();
	FootstepTimer -= DeltaSeconds;
	if (FootstepTimer <= 0.f)
	{
		// 走る速さに応じて間隔を変える
		const float SpeedRatio = BaseWalkSpeed > 0.f ? FMath::Clamp(Move->Velocity.Size2D() / BaseWalkSpeed, 0.4f, 1.f) : 1.f;
		FootstepTimer = FootstepInterval / SpeedRatio * (bWater ? 1.4f : 1.f);
		USoundBase* Sound = bWater && WaterFootstepSound ? WaterFootstepSound.Get() : FootstepSound.Get();
		if (Sound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation() - FVector(0.f, 0.f, 80.f));
		}
	}
}

void AERPlayerCharacter::ShowMessage(const FText& Message, float Duration)
{
	if (AERPlayerController* PC = Cast<AERPlayerController>(GetController()))
	{
		PC->ShowMessage(Message, Duration);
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
