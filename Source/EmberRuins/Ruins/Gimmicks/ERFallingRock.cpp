// EmberRuins - 落石

#include "Ruins/Gimmicks/ERFallingRock.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	constexpr float FallTime = 0.45f;
}

AERFallingRock::AERFallingRock()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Marker = ERShapes::AddPart(this, Root, TEXT("Marker"), ERShapes::EShape::Cylinder, FVector(0.f, 0.f, 3.f), FRotator::ZeroRotator, FVector(0.1f, 0.1f, 0.02f), nullptr);
	Rock = ERShapes::AddPart(this, Root, TEXT("Rock"), ERShapes::EShape::Sphere, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.9f, 1.6f, 1.5f),
		ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_CaveRock.MI_CaveRock")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RockMesh(TEXT("/Game/EmberRuins/Meshes/SM_Rock_C.SM_Rock_C"));
	if (RockMesh.Succeeded())
	{
		Rock->SetStaticMesh(RockMesh.Object);
	}
	Rock->SetVisibility(false);
}

void AERFallingRock::BeginPlay()
{
	Super::BeginPlay();

	ERShapes::ApplyGlow(Marker, FLinearColor(1.f, 0.12f, 0.05f), 2.f);

	// 天井の高さを調べ、天井の少し下から落とす
	FHitResult Hit;
	const FVector From = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ERRockCeiling), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, From + FVector(0.f, 0.f, 1500.f), ECC_Camera, Params))
	{
		DropHeight = FMath::Max(Hit.Distance - 30.f, 200.f);
	}
}

void AERFallingRock::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(DustFx))
	{
		DustFx->Deactivate();
	}
	Super::EndPlay(Reason);
}

void AERFallingRock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bLanded)
	{
		return;
	}
	Elapsed += DeltaSeconds;

	// 予告の円は、落ちる瞬間にちょうど当たる広さになる
	const float Grow = FMath::Clamp(Elapsed / WarnTime, 0.f, 1.f);
	const float Width = HitRadius * 2.f / 100.f * Grow;
	Marker->SetRelativeScale3D(FVector(Width, Width, 0.02f));

	const float Fall = (Elapsed - (WarnTime - FallTime)) / FallTime;
	if (Fall >= 0.f)
	{
		Rock->SetVisibility(true);
		Rock->SetRelativeLocation(FVector(0.f, 0.f, 50.f + DropHeight * (1.f - FMath::Square(FMath::Min(Fall, 1.f)))));
		Rock->AddLocalRotation(FRotator(200.f, 120.f, 0.f) * DeltaSeconds);
	}
	if (Elapsed >= WarnTime)
	{
		Land();
	}
}

void AERFallingRock::Land()
{
	bLanded = true;
	Marker->SetVisibility(false);
	Rock->SetVisibility(false);

	const FVector Ground = GetActorLocation();
	ERSfx::PlayAt(this, TEXT("SW_Crumble"), Ground);
	if (UNiagaraSystem* Dust = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/EmberRuins/FX/N_Dust.N_Dust")))
	{
		DustFx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dust, Ground);
	}

	if (AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const FVector Delta = Player->GetActorLocation() - Ground;
		if (Delta.Size2D() <= HitRadius && FMath::Abs(Delta.Z) < 220.f)
		{
			Player->TryTakeHit(Damage, this, Ground);
		}
		else if (Delta.Size2D() < 700.f)
		{
			if (AERPlayerController* PC = Cast<AERPlayerController>(Player->GetController()))
			{
				PC->StartShake(0.2f, 0.35f);
			}
		}
	}
	SetLifeSpan(0.5f);
}
