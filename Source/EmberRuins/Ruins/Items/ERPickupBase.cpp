// EmberRuins - 取得物の基底クラス

#include "Ruins/Items/ERPickupBase.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AERPickupBase::AERPickupBase()
{
	PrimaryActorTick.bCanEverTick = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(80.f);
	Sphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Sphere);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Sphere);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.4f));

	// 仮の見た目（BP 側で差し替える）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GoldMat(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));
	if (GoldMat.Succeeded())
	{
		Mesh->SetMaterial(0, GoldMat.Object);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Sphere);
	Glow->SetIntensity(500.f);
	Glow->SetAttenuationRadius(350.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.8f, 0.4f));
	Glow->SetCastShadows(false);

	Spinner = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Spinner"));
	Spinner->RotationRate = FRotator(0.f, 110.f, 0.f);
}

void AERPickupBase::BeginPlay()
{
	Super::BeginPlay();

	// 再読み込み後に、取得済みの配置を残さない
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (Progress && IsAlreadyCollected(Progress))
	{
		for (AActor* Linked : HideOnCollect)
		{
			if (Linked)
			{
				Linked->SetActorHiddenInGame(true);
			}
		}
		Destroy();
		return;
	}

	// 光る部品（タグ ERGlow）は、取得物の光の色で発光させる
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part->ComponentHasTag(TEXT("ERGlow")))
		{
			ERShapes::ApplyGlow(Part, Glow->GetLightColor(), 5.f);
		}
	}

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &AERPickupBase::HandleBeginOverlap);

	// すでに重なっている状態で始まった場合も処理する
	TArray<AActor*> InitialOverlaps;
	Sphere->GetOverlappingActors(InitialOverlaps, AERPlayerCharacter::StaticClass());
	for (AActor* Overlapped : InitialOverlaps)
	{
		HandleBeginOverlap(Sphere, Overlapped, nullptr, 0, false, FHitResult());
	}
}

void AERPickupBase::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(OtherActor);
	if (bCollected || !Player || Player->GetHealth()->IsDead())
	{
		return;
	}

	if (TryCollect(Player))
	{
		bCollected = true;
		for (AActor* Linked : HideOnCollect)
		{
			if (Linked)
			{
				Linked->SetActorHiddenInGame(true);
			}
		}
		OnPickedUpBP(Player);

		// 演出が再生できるよう、少しだけ残してから消す
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		SetLifeSpan(3.f);
	}
}
