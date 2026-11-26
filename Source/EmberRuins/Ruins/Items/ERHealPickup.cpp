// EmberRuins - 聖水の壺

#include "Ruins/Items/ERHealPickup.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERHealPickup::AERHealPickup()
{
	// 緑の聖水が入ったフラスコ（丸い胴、首、木の栓、金の帯）
	Mesh->SetStaticMesh(nullptr);
	UMaterialInterface* Liquid = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Moss.MI_ER_Moss"));
	UMaterialInterface* Wood = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Wood.MI_ER_Wood"));
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	ERShapes::AddPart(this, Sphere, TEXT("FlaskBody"), ERShapes::EShape::Sphere, FVector(0.f, 0.f, -8.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.5f), Liquid)->ComponentTags.Add(TEXT("ERGlow"));
	ERShapes::AddPart(this, Sphere, TEXT("FlaskNeck"), ERShapes::EShape::Cylinder, FVector(0.f, 0.f, 26.f), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.3f), Liquid)->ComponentTags.Add(TEXT("ERGlow"));
	ERShapes::AddPart(this, Sphere, TEXT("FlaskBand"), ERShapes::EShape::Cylinder, FVector(0.f, 0.f, 38.f), FRotator::ZeroRotator, FVector(0.22f, 0.22f, 0.05f), Gold);
	ERShapes::AddPart(this, Sphere, TEXT("FlaskCork"), ERShapes::EShape::Cylinder, FVector(0.f, 0.f, 46.f), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 0.12f), Wood);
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
