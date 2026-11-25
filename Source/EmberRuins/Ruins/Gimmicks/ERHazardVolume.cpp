// EmberRuins - 罠

#include "Ruins/Gimmicks/ERHazardVolume.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

AERHazardVolume::AERHazardVolume()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(120.f, 120.f, 100.f));
	Zone->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Zone);
}

void AERHazardVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// イベントに頼らず、毎フレーム重なりを調べる（スポーン直後や再開直後でも確実に効く）
	TArray<AActor*> Targets;
	Zone->GetOverlappingActors(Targets, AERPlayerCharacter::StaticClass());

	const bool bNowInside = Targets.Num() > 0;
	if (bNowInside != bPlayerInside)
	{
		bPlayerInside = bNowInside;
		OnPlayerInsideChanged(bPlayerInside);
	}

	for (AActor* Target : Targets)
	{
		UGameplayStatics::ApplyDamage(Target, DamagePerSecond * DeltaSeconds, nullptr, this, nullptr);
	}
}
