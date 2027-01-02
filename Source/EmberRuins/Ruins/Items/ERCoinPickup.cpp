// EmberRuins - 古代の金貨

#include "Ruins/Items/ERCoinPickup.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"

AERCoinPickup::AERCoinPickup()
{
	// 立てた金貨（回転は基底クラスが付ける）
	Mesh->SetStaticMesh(nullptr);
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	ERShapes::AddPart(this, Sphere, TEXT("Coin"), ERShapes::EShape::Cylinder, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(0.55f, 0.55f, 0.07f), Gold);
	ERShapes::AddPart(this, Sphere, TEXT("Emblem"), ERShapes::EShape::Cylinder, FVector::ZeroVector, FRotator(90.f, 0.f, 0.f), FVector(0.3f, 0.3f, 0.1f), Gold)->ComponentTags.Add(TEXT("ERGlow"));
	Glow->SetLightColor(FLinearColor(1.f, 0.7f, 0.15f));
}

bool AERCoinPickup::TryCollect(AERPlayerCharacter* Player)
{
	UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (!Progress || PickupId.IsNone())
	{
		return false;
	}
	Progress->CollectedCoinIds.Add(PickupId);

	const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	Player->ShowMessage(FText::FromString(FString::Printf(TEXT("古代の金貨を見つけた（%d / %d）"),
		Progress->CollectedCoinIds.Num(), GameMode ? GameMode->GetTotalCoins() : 0)));
	ERSfx::Play(this, TEXT("SW_Pick"));
	return true;
}

bool AERCoinPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return !PickupId.IsNone() && Progress->CollectedCoinIds.Contains(PickupId);
}
