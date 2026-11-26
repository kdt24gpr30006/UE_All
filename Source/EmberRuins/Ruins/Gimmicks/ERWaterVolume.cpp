// EmberRuins - 水場

#include "Ruins/Gimmicks/ERWaterVolume.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

AERWaterVolume::AERWaterVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(500.f, 450.f, 100.f));
	Zone->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Zone);
}

void AERWaterVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// イベントに頼らず、毎フレーム重なりを見る
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}

	const bool bNowInside = Zone->IsOverlappingActor(Player);
	if (bNowInside != bPlayerInside)
	{
		bPlayerInside = bNowInside;
		Player->SetWaterSlow(this, bNowInside ? SpeedMultiplier : 1.f);
	}
}
