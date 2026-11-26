// EmberRuins - 灯火

#include "Ruins/Gimmicks/ERSavePoint.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AERSavePoint::AERSavePoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(150.f);
	Sphere->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Sphere);

	// 仮の見た目: 台座（BP 側で差し替える）
	Pedestal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pedestal"));
	Pedestal->SetupAttachment(Sphere);
	Pedestal->SetRelativeLocation(FVector(0.f, 0.f, -40.f));
	Pedestal->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.8f));
	Pedestal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		Pedestal->SetStaticMesh(CylinderMesh.Object);
	}

	LightFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("LightFX"));
	LightFX->SetupAttachment(Sphere);
	LightFX->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
	LightFX->bAutoActivate = false;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Sphere);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	Light->SetIntensity(5000.f);
	Light->SetLightColor(FLinearColor(0.3f, 0.7f, 1.f));
	Light->SetAttenuationRadius(600.f);
	Light->SetVisibility(false);
}

void AERSavePoint::BeginPlay()
{
	Super::BeginPlay();

	// 読み込み後、最後に灯した灯火なら、灯った状態にしておく
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (Progress && !SavePointId.IsNone() && Progress->LastSavePointId == SavePointId)
	{
		SetLit(true);
	}

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &AERSavePoint::HandleBeginOverlap);

	TArray<AActor*> InitialOverlaps;
	Sphere->GetOverlappingActors(InitialOverlaps, AERPlayerCharacter::StaticClass());
	for (AActor* Overlapped : InitialOverlaps)
	{
		HandleBeginOverlap(Sphere, Overlapped, nullptr, 0, false, FHitResult());
	}
}

void AERSavePoint::SetLit(bool bInitial)
{
	LightFX->Activate(true);
	Light->SetVisibility(true);
	OnLit(bInitial);
}

void AERSavePoint::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(OtherActor);
	UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (!Player || !Progress || Player->GetHealth()->IsDead() || SavePointId.IsNone())
	{
		return;
	}

	// すでにこの灯火で保存済みなら、何もしない（歩き回るたびに保存しない）
	if (Progress->LastSavePointId == SavePointId)
	{
		return;
	}

	// 崩壊中は保存しない
	const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	if (GameMode && GameMode->GetPhase() == EERGamePhase::Collapsing)
	{
		Player->ShowMessage(FText::FromString(TEXT("崩壊が始まっている。保存している暇はない")));
		return;
	}

	if (Progress->SaveProgress(Player, SavePointId))
	{
		SetLit(false);
		Player->ShowMessage(FText::FromString(TEXT("灯火が灯った（保存しました）")));
		ERSfx::Play(this, TEXT("SW_Lamp"));
	}
	else
	{
		Player->ShowMessage(FText::FromString(TEXT("保存に失敗した")));
	}
}
