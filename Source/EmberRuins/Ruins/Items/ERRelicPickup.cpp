// EmberRuins - 遺物

#include "Ruins/Items/ERRelicPickup.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Components/SphereComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERRelicPickup::AERRelicPickup()
{
	// 金の輪をはめた、青白い双錐の水晶（遺物）
	Mesh->SetStaticMesh(nullptr);
	UMaterialInterface* Crystal = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Water.MI_ER_Water"));
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	ERShapes::AddPart(this, Sphere, TEXT("CrystalTop"), ERShapes::EShape::Cone, FVector(0.f, 0.f, 26.f), FRotator::ZeroRotator, FVector(0.38f, 0.38f, 0.52f), Crystal)->ComponentTags.Add(TEXT("ERGlow"));
	ERShapes::AddPart(this, Sphere, TEXT("CrystalBottom"), ERShapes::EShape::Cone, FVector(0.f, 0.f, -26.f), FRotator(0.f, 0.f, 180.f), FVector(0.38f, 0.38f, 0.52f), Crystal)->ComponentTags.Add(TEXT("ERGlow"));
	ERShapes::AddPart(this, Sphere, TEXT("CrystalRing"), ERShapes::EShape::Cylinder, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.04f), Gold);
	Glow->SetLightColor(FLinearColor(0.35f, 0.8f, 1.f));
	Glow->SetIntensity(900.f);

	// 周りに漂う光の粒
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> GlowFx(TEXT("/Game/EmberRuins/FX/N_RelicGlow.N_RelicGlow"));
	UNiagaraComponent* Particles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("GlowParticles"));
	Particles->SetupAttachment(Sphere);
	if (GlowFx.Succeeded())
	{
		Particles->SetAsset(GlowFx.Object);
	}
}

bool AERRelicPickup::TryCollect(AERPlayerCharacter* Player)
{
	UERInventoryComponent* Inventory = Player->GetInventory();
	if (!Inventory->AddRelic(PickupId))
	{
		return false;
	}

	Player->ShowMessage(FText::FromString(FString::Printf(TEXT("遺物を手に入れた（%d / 3）"), Inventory->GetRelicCount())));
	ERSfx::Play(this, TEXT("SW_Relic"));
	return true;
}

bool AERRelicPickup::IsAlreadyCollected(const UERGameInstance* Progress) const
{
	return Progress->CollectedRelicIds.Contains(PickupId);
}
