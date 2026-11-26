// EmberRuins - 聖水の壺

#include "Ruins/Items/ERHealPickup.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERHealPickup::AERHealPickup()
{
	// 緑色に光る壺
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HealMat(TEXT("/Game/EmberRuins/Materials/MI_ER_Moss.MI_ER_Moss"));
	if (HealMat.Succeeded())
	{
		Mesh->SetMaterial(0, HealMat.Object);
	}
	Glow->SetLightColor(FLinearColor(0.4f, 1.f, 0.5f));
}

bool AERHealPickup::TryCollect(AERPlayerCharacter* Player)
{
	UERHealthComponent* Health = Player->GetHealth();
	if (Health->GetHpRatio() >= 1.f)
	{
		// 満タンの時は消費しない（後で使えるよう壺を残す）
		Player->ShowMessage(FText::FromString(TEXT("体力は満タンだ")));
		return false;
	}

	Health->HealFull();

	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (!PickupId.IsNone())
		{
			Progress->UsedPickupIds.Add(PickupId);
		}
	}

	Player->ShowMessage(FText::FromString(TEXT("聖水で体力が回復した")));
	ERSfx::Play(this, TEXT("SW_Heal"));
	return true;
}

bool AERHealPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return !PickupId.IsNone() && Progress->UsedPickupIds.Contains(PickupId);
}
