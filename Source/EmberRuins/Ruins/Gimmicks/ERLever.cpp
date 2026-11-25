// EmberRuins - レバー

#include "Ruins/Gimmicks/ERLever.h"
#include "Ruins/Gimmicks/ERDoor.h"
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
}

void AERLever::BeginPlay()
{
	Super::BeginPlay();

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
