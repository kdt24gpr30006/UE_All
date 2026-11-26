// EmberRuins - レバー

#include "Ruins/Gimmicks/ERLever.h"
#include "Ruins/Gimmicks/ERDoor.h"
#include "Ruins/Core/ERShapes.h"
#include "Components/PointLightComponent.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AERLever::AERLever()
{
	PrimaryActorTick.bCanEverTick = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(110.f);
	Sphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Sphere);

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(Sphere);
	Base->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Base->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	Base->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.4f));

	Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	Handle->SetupAttachment(Sphere);
	Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Handle->SetRelativeLocation(FVector(0.f, 0.f, -50.f));
	Handle->SetRelativeRotation(FRotator(0.f, 0.f, -35.f));
	Handle->SetRelativeScale3D(FVector(0.1f, 0.1f, 1.f));

	// 仮の見た目（BP 側で差し替える）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CubeMesh.Succeeded())
	{
		Base->SetStaticMesh(CubeMesh.Object);
	}
	if (CylinderMesh.Succeeded())
	{
		Handle->SetStaticMesh(CylinderMesh.Object);
	}

	// 石の台座、木の柄、金の握り玉、金の輪と灯りで、スイッチだと分かる見た目にする
	UMaterialInterface* Stone = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_RS_Pillar.MI_RS_Pillar"));
	UMaterialInterface* Wood = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Wood.MI_ER_Wood"));
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	Base->SetMaterial(0, Stone);
	Handle->SetMaterial(0, Wood);
	Base->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.4f));
	// 柄の先の握り玉（柄の縮尺 0.1,0.1,1 を打ち消す）
	UStaticMeshComponent* Knob = ERShapes::AddPart(this, Handle, TEXT("Knob"), ERShapes::EShape::Sphere, FVector(0.f, 0.f, 50.f), FRotator::ZeroRotator, FVector(3.f, 3.f, 0.3f), Gold);
	Knob->ComponentTags.Add(TEXT("ERGlow"));
	ERShapes::AddPart(this, Sphere, TEXT("Ring"), ERShapes::EShape::Cylinder, FVector(0.f, 0.f, -48.f), FRotator::ZeroRotator, FVector(0.7f, 0.7f, 0.03f), Gold);

	UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Sphere);
	Lamp->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	Lamp->SetIntensity(600.f);
	Lamp->SetAttenuationRadius(300.f);
	Lamp->SetLightColor(FLinearColor(1.f, 0.6f, 0.2f));
	Lamp->SetCastShadows(false);
}

void AERLever::BeginPlay()
{
	Super::BeginPlay();

	// 握り玉を橙に光らせる
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part->ComponentHasTag(TEXT("ERGlow")))
		{
			ERShapes::ApplyGlow(Part, FLinearColor(1.f, 0.45f, 0.1f), 6.f);
		}
	}

	// 再読み込み後は、作動済みなら扉は扉側が復元するので、見た目だけ戻す
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (Progress && !LeverId.IsNone() && Progress->UsedPickupIds.Contains(LeverId))
	{
		Activate(true);
		return;
	}

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &AERLever::HandleBeginOverlap);

	TArray<AActor*> InitialOverlaps;
	Sphere->GetOverlappingActors(InitialOverlaps, AERPlayerCharacter::StaticClass());
	for (AActor* Overlapped : InitialOverlaps)
	{
		HandleBeginOverlap(Sphere, Overlapped, nullptr, 0, false, FHitResult());
	}
}

void AERLever::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(OtherActor);
	if (bActivated || !Player || Player->GetHealth()->IsDead())
	{
		return;
	}

	Activate(false);
}

void AERLever::Activate(bool bSilent)
{
	if (bActivated)
	{
		return;
	}

	bActivated = true;
	Handle->SetRelativeRotation(FRotator(0.f, 0.f, 35.f));

	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (!LeverId.IsNone())
		{
			Progress->UsedPickupIds.Add(LeverId);
		}
	}

	if (!bSilent)
	{
		for (AERDoor* Door : Doors)
		{
			if (Door)
			{
				Door->Open();
			}
		}
		OnActivatedBP();
	}
}
