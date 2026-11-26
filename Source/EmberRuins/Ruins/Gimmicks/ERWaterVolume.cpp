// EmberRuins - 水場

#include "Ruins/Gimmicks/ERWaterVolume.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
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

	// 足元が水の高さにあり、箱の平面（x, y）の中にいる時だけ水中とする（岸の床には効かせない）
	const FVector Local = Zone->GetComponentTransform().InverseTransformPosition(Player->GetActorLocation());
	const FVector Extent = Zone->GetScaledBoxExtent();
	const float FootZ = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float TopZ = Zone->GetComponentLocation().Z + Extent.Z;
	const bool bNowInside = FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FootZ <= TopZ;
	if (bNowInside != bPlayerInside)
	{
		bPlayerInside = bNowInside;
		Player->SetWaterSlow(this, bNowInside ? SpeedMultiplier : 1.f);
	}
}
