// EmberRuins - 崩れる足場

#include "Ruins/Gimmicks/ERCrumbleFloor.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERShapes.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

AERCrumbleFloor::AERCrumbleFloor()
{
	PrimaryActorTick.bCanEverTick = true;

	UMaterialInterface* Stone = ERShapes::FindMaterial(TEXT("/Game/EmberRuins/Materials/MI_RS_Rubble.MI_RS_Rubble"));

	// 大きさはアクタの縮尺で変えられる（既定は 200 x 200 x 30）
	Slab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Slab"));
	SetRootComponent(Slab);
	Slab->SetStaticMesh(ERShapes::FindShape(ERShapes::EShape::Cube));
	Slab->SetRelativeScale3D(FVector(2.f, 2.f, 0.3f));
	Slab->SetMobility(EComponentMobility::Movable);
	Slab->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Slab->SetVisibility(false);
	Slab->SetCanEverAffectNavigation(false);

	Visual = ERShapes::AddPart(this, Slab, TEXT("Visual"), ERShapes::EShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, Stone);
	Visual->SetCastShadow(true);
}

void AERCrumbleFloor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);

	switch (Phase)
	{
	case EPhase::Ready:
		if (Player && Player->GetMovementBaseObject() == Slab)
		{
			Phase = EPhase::Shaking;
			Elapsed = 0.f;
			ERSfx::PlayAt(this, TEXT("SW_Crumble"), GetActorLocation());
		}
		break;

	case EPhase::Shaking:
		Elapsed += DeltaSeconds;
		Visual->SetWorldLocation(GetActorLocation() + FVector(FMath::FRandRange(-4.f, 4.f), FMath::FRandRange(-4.f, 4.f), 0.f));
		if (Elapsed >= ShakeTime)
		{
			Phase = EPhase::Fallen;
			Elapsed = 0.f;
			Slab->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		break;

	case EPhase::Fallen:
		Elapsed += DeltaSeconds;
		if (Elapsed < 1.f)
		{
			Visual->SetWorldLocation(GetActorLocation() - FVector(0.f, 0.f, 490.f * Elapsed * Elapsed));
		}
		else
		{
			Visual->SetVisibility(false);
		}
		if (Elapsed >= RespawnTime)
		{
			// プレイヤーが重なっている間は戻さない（埋まるのを防ぐ）
			if (Player && Slab->Bounds.GetBox().Intersect(Player->GetCapsuleComponent()->Bounds.GetBox()))
			{
				break;
			}
			Phase = EPhase::Ready;
			Visual->SetWorldLocation(GetActorLocation());
			Visual->SetVisibility(true);
			Slab->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
		break;
	}
}
