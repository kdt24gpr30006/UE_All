// EmberRuins - 槍の罠

#include "Ruins/Gimmicks/ERSpikeTrap.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

namespace
{
	// 槍の長さは 130。軸の高さがこの値の時、穂先がちょうど床の下に隠れる
	constexpr float HiddenZ = -140.f;
	constexpr float WarnZ = -112.f;
	constexpr float OutZ = 0.f;
}

AERSpikeTrap::AERSpikeTrap()
{
	PrimaryActorTick.bCanEverTick = true;

	// 原点は床の表面
	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(110.f, 110.f, 130.f));
	Zone->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Zone);

	UMaterialInterface* Dark = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_RS_Dark.MI_RS_Dark"));
	UMaterialInterface* Gold = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_ER_Gold.MI_ER_Gold"));

	// 床の枠（引っ込んでいる時も、罠の場所が分かるように）
	ERShapes::AddPart(this, Zone, TEXT("Plate"), ERShapes::EShape::Cube, FVector(0.f, 0.f, 1.f), FRotator::ZeroRotator, FVector(2.2f, 2.2f, 0.04f), Dark);

	Spears = CreateDefaultSubobject<USceneComponent>(TEXT("Spears"));
	Spears->SetupAttachment(Zone);
	Spears->SetRelativeLocation(FVector(0.f, 0.f, HiddenZ));

	for (int32 X = 0; X < 3; ++X)
	{
		for (int32 Y = 0; Y < 3; ++Y)
		{
			const FVector Loc((X - 1) * 70.f, (Y - 1) * 70.f, 0.f);
			ERShapes::AddPart(this, Zone, *FString::Printf(TEXT("Hole%d%d"), X, Y), ERShapes::EShape::Cylinder, Loc + FVector(0.f, 0.f, 3.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 0.02f), Gold);
			ERShapes::AddPart(this, Spears, *FString::Printf(TEXT("Shaft%d%d"), X, Y), ERShapes::EShape::Cylinder, Loc + FVector(0.f, 0.f, 45.f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 0.9f), Dark);
			ERShapes::AddPart(this, Spears, *FString::Printf(TEXT("Tip%d%d"), X, Y), ERShapes::EShape::Cone, Loc + FVector(0.f, 0.f, 110.f), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.4f), Gold);
		}
	}

	WarnLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarnLight"));
	WarnLight->SetupAttachment(Zone);
	WarnLight->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	WarnLight->SetLightColor(FLinearColor(1.f, 0.25f, 0.08f));
	WarnLight->SetIntensity(1500.f);
	WarnLight->SetAttenuationRadius(350.f);
	WarnLight->SetCastShadows(false);
	WarnLight->SetVisibility(false);

	Height = HiddenZ;
}

void AERSpikeTrap::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Cycle = IdleTime + WarnTime + OutTime;
	const float Time = FMath::Fmod(static_cast<float>(GetWorld()->GetTimeSeconds()) + PhaseOffset, Cycle);
	const bool bWarning = Time >= IdleTime && Time < IdleTime + WarnTime;
	const bool bOut = Time >= IdleTime + WarnTime;

	// 突き出しは一瞬、引っ込みはゆっくり
	const float Goal = bOut ? OutZ : (bWarning ? WarnZ : HiddenZ);
	Height = FMath::FInterpConstantTo(Height, Goal, DeltaSeconds, bOut ? 2400.f : 400.f);
	const FVector Rattle = bWarning ? FVector(FMath::FRandRange(-2.f, 2.f), FMath::FRandRange(-2.f, 2.f), 0.f) : FVector::ZeroVector;
	Spears->SetRelativeLocation(FVector(0.f, 0.f, Height) + Rattle);

	if (bWarning != bWasWarning)
	{
		bWasWarning = bWarning;
		WarnLight->SetVisibility(bWarning);
	}
	if (bOut && !bWasOut)
	{
		ERSfx::PlayAt(this, TEXT("SW_Spike"), GetActorLocation(), 0.7f);
	}
	bWasOut = bOut;

	if (bOut)
	{
		TArray<AActor*> Targets;
		Zone->GetOverlappingActors(Targets, AERPlayerCharacter::StaticClass());
		for (AActor* Target : Targets)
		{
			CastChecked<AERPlayerCharacter>(Target)->TryTakeHit(Damage, this, GetActorLocation());
		}
	}
}
