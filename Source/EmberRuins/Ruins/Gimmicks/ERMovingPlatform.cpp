// EmberRuins - 動く足場

#include "Ruins/Gimmicks/ERMovingPlatform.h"
#include "Ruins/Core/ERShapes.h"

AERMovingPlatform::AERMovingPlatform()
{
	PrimaryActorTick.bCanEverTick = true;
	// 乗っているキャラクターより先に動かす（がたつきを防ぐ）
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	Slab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slab"));
	SetRootComponent(Slab);
	Slab->SetStaticMesh(ERShapes::FindShape(ERShapes::EShape::Cube));
	Slab->SetMaterial(0, ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_RS_Pillar.MI_RS_Pillar")));
	Slab->SetRelativeScale3D(FVector(2.2f, 2.2f, 0.3f));
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Slab->SetCanEverAffectNavigation(false);
}

void AERMovingPlatform::BeginPlay()
{
	Super::BeginPlay();
	Start = GetActorLocation();
}

void AERMovingPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 待つ → 行く → 待つ → 戻る
	const float Leg = MoveTime + WaitTime;
	Elapsed = FMath::Fmod(Elapsed + DeltaSeconds, Leg * 2.f);
	const bool bReturning = Elapsed >= Leg;
	const float LegTime = bReturning ? Elapsed - Leg : Elapsed;
	const float Alpha = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((LegTime - WaitTime) / MoveTime, 0.f, 1.f));
	SetActorLocation(Start + Travel * (bReturning ? 1.f - Alpha : Alpha));
}
