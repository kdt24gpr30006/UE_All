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

AERPlayerCharacter::AERPlayerCharacter()
{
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
