// EmberRuins - 守護者

#include "Ruins/AI/ERGuardian.h"
#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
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
}

void AERGuardian::SetChasing(bool bChasing)
{
	GetCharacterMovement()->MaxWalkSpeed = bChasing ? ChaseSpeed : PatrolSpeed;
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
