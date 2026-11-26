// EmberRuins - 水場

#include "Ruins/Gimmicks/ERWaterVolume.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Ruins/AI/ERGuardian.h"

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

	// イベントに頼らず、毎フレーム位置を見る。
	// 足元が水の高さにあり、箱の平面（x, y）の中にいる時だけ水中とする（岸の床には効かせない）
	const FVector Extent = Zone->GetScaledBoxExtent();
	const float TopZ = Zone->GetComponentLocation().Z + Extent.Z;
	auto IsInside = [&](const ACharacter* Character)
	{
		const FVector Loc = Character->GetActorLocation();
		const FVector Local = Zone->GetComponentTransform().InverseTransformPosition(Loc);
		const float FootZ = Loc.Z - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FootZ <= TopZ;
	};

	if (AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		const bool bNowInside = IsInside(Player);
		if (bNowInside != bPlayerInside)
		{
			bPlayerInside = bNowInside;
			Player->SetWaterSlow(this, bNowInside ? SpeedMultiplier : 1.f);
		}
	}

	// 守護者も水の中では遅くなり、体が沈んで見える
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		AERGuardian* Guardian = *It;
		const bool bNowInside = IsInside(Guardian);
		if (bNowInside != GuardiansInside.Contains(Guardian))
		{
			if (bNowInside)
			{
				GuardiansInside.Add(Guardian);
			}
			else
			{
				GuardiansInside.Remove(Guardian);
			}
			Guardian->SetWaterSlow(this, bNowInside ? GuardianSpeedMultiplier : 1.f);
		}
	}
}
