// EmberRuins - 守護者

#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Core/ERSfx.h"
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
}

void AERGuardian::SetChasing(bool bChasing)
{
	GetCharacterMovement()->MaxWalkSpeed = bChasing ? ChaseSpeed : PatrolSpeed;
	EyeLight->SetVisibility(bChasing);

	if (bChasing && !bWasChasing)
	{
		// 見つかった瞬間: 一瞬だけ時間を遅くし（ヒットストップ）、画面を揺らす
		UGameplayStatics::SetGlobalTimeDilation(this, 0.1f);
		GetWorldTimerManager().SetTimer(HitStopTimer, [this]()
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		}, 0.015f, false);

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

	// 接触ダメージ: イベントに頼らず、距離で毎フレーム判定する
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextContactTime)
	{
		return;
	}

	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->GetHealth()->IsDead())
	{
		return;
	}

	const float Reach = GetCapsuleComponent()->GetScaledCapsuleRadius()
		+ Player->GetCapsuleComponent()->GetScaledCapsuleRadius() + 30.f;
	const FVector Delta = Player->GetActorLocation() - GetActorLocation();
	if (Delta.Size2D() <= Reach && FMath::Abs(Delta.Z) < 120.f)
	{
		UGameplayStatics::ApplyDamage(Player, ContactDamage, GetController(), this, nullptr);
		NextContactTime = Now + ContactCooldown;
	}
}
