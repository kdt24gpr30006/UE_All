// EmberRuins - 遺物

#include "Ruins/Items/ERRelicPickup.h"
#include "Ruins/Core/ERSfx.h"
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
	// 青白く光る菱形の遺物
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RelicMat(TEXT("/Game/EmberRuins/Materials/MI_ER_Water.MI_ER_Water"));
	if (RelicMat.Succeeded())
	{
		Mesh->SetMaterial(0, RelicMat.Object);
	}

	Mesh->SetRelativeRotation(FRotator(45.f, 0.f, 45.f));
	Mesh->SetRelativeScale3D(FVector(0.35f));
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
