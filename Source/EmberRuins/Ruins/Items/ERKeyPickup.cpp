// EmberRuins - 鍵

#include "Ruins/Items/ERKeyPickup.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Components/PointLightComponent.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"

AERKeyPickup::AERKeyPickup()
{
	// 輪、軸、2 つの歯でできた古い鍵（横向きで、ゆっくり回る）
	Mesh->SetStaticMesh(nullptr);
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	using ERShapes::EShape;
	KeyParts.Add(ERShapes::AddPart(this, Sphere, TEXT("KeyBow"), EShape::Cylinder, FVector(-34.f, 0.f, 0.f), FRotator(0.f, 0.f, 90.f), FVector(0.34f, 0.34f, 0.07f), Gold));
	KeyParts.Add(ERShapes::AddPart(this, Sphere, TEXT("KeyShaft"), EShape::Cylinder, FVector(14.f, 0.f, 0.f), FRotator(90.f, 0.f, 0.f), FVector(0.08f, 0.08f, 0.75f), Gold));
	KeyParts.Add(ERShapes::AddPart(this, Sphere, TEXT("KeyTooth1"), EShape::Cube, FVector(44.f, 0.f, -12.f), FRotator::ZeroRotator, FVector(0.1f, 0.07f, 0.22f), Gold));
	KeyParts.Add(ERShapes::AddPart(this, Sphere, TEXT("KeyTooth2"), EShape::Cube, FVector(26.f, 0.f, -9.f), FRotator::ZeroRotator, FVector(0.1f, 0.07f, 0.16f), Gold));
	Glow->SetIntensity(700.f);
}

void AERKeyPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 種類ごとに色を変える（石＝灰、青銅＝木の茶、黄金＝金）
	const TCHAR* Path = TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold");
	FLinearColor Light(1.f, 0.8f, 0.4f);
	if (KeyType == EERKeyType::Stone)
	{
		Path = TEXT("/Game/EmberRuins/Materials/MI_RS_Pillar.MI_RS_Pillar");
		Light = FLinearColor(0.7f, 0.85f, 1.f);
	}
	else if (KeyType == EERKeyType::Bronze)
	{
		Path = TEXT("/Game/EmberRuins/Materials/MI_ER_Wood.MI_ER_Wood");
		Light = FLinearColor(1.f, 0.55f, 0.25f);
	}

	if (UMaterialInterface* Mat = ERShapes::FindMaterial(Path))
	{
		for (UStaticMeshComponent* Part : KeyParts)
		{
			Part->SetMaterial(0, Mat);
		}
	}
	Glow->SetLightColor(Light);
}

bool AERKeyPickup::TryCollect(AERPlayerCharacter* Player)
{
	if (KeyType == EERKeyType::None)
	{
		return false;
	}

	Player->GetInventory()->AddKey(KeyType);

	Player->ShowMessage(FText::FromString(FString::Printf(TEXT("%s の鍵を手に入れた"), *ERKeyDisplayName(KeyType))));
	ERSfx::Play(this, TEXT("SW_Pick"));
	return true;
}

bool AERKeyPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return Progress->OwnedKeys.Contains(KeyType);
}
