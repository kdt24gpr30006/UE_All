// EmberRuins - 小石

#include "Ruins/Items/ERPebble.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/Core/ERSfx.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERPebble::AERPebble()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 6.f;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(8.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// 罠や取得物の範囲は WorldDynamic を止めてしまうので、視線と同じ Camera として飛ばす
	Sphere->SetCollisionObjectType(ECC_Camera);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); // 守護者の体
	SetRootComponent(Sphere);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Sphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.2f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rock(TEXT("/Game/EmberRuins/Meshes/SM_Rock_B.SM_Rock_B"));
	if (Rock.Succeeded())
	{
		Mesh->SetStaticMesh(Rock.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.35f;
	Movement->Friction = 0.5f;
	Movement->OnProjectileBounce.AddDynamic(this, &AERPebble::HandleBounce);
}

void AERPebble::Throw(const FVector& Velocity)
{
	ThrownFrom = GetActorLocation();
	if (AActor* Thrower = GetOwner())
	{
		ThrownFrom = Thrower->GetActorLocation();
		Sphere->IgnoreActorWhenMoving(Thrower, true);
	}
	Movement->Velocity = Velocity;
	Movement->UpdateComponentVelocity();
}

void AERPebble::HandleBounce(const FHitResult& Hit, const FVector& ImpactVelocity)
{
	if (bNoiseMade)
	{
		return;
	}
	bNoiseMade = true;
	AERGuardian* Struck = Cast<AERGuardian>(Hit.GetActor());
	if (Struck)
	{
		Struck->TakePebbleHit(Damage * (Struck->IsHeadHeight(Hit.ImpactPoint.Z) ? HeadMultiplier : 1.f), Hit.ImpactPoint, ThrownFrom);
	}
	else
	{
		ERSfx::PlayAt(this, TEXT("SW_Pebble"), GetActorLocation(), 1.f, 3000.f);
	}
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		if (*It == Struck)
		{
			continue;
		}
		if (AERGuardianController* Brain = Cast<AERGuardianController>(It->GetController()))
		{
			Brain->HearNoise(GetActorLocation(), NoiseRadius);
		}
	}
}
