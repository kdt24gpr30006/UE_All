// EmberRuins - 脱出地点

#include "Ruins/Gimmicks/EREscapeZone.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AEREscapeZone::AEREscapeZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	Zone->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Zone->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	SetRootComponent(Zone);
}

void AEREscapeZone::BeginPlay()
{
	Super::BeginPlay();

	Zone->OnComponentBeginOverlap.AddDynamic(this, &AEREscapeZone::HandleBeginOverlap);

	// すでに重なっている状態で始まった場合も処理する
	TArray<AActor*> InitialOverlaps;
	Zone->GetOverlappingActors(InitialOverlaps, AERPlayerCharacter::StaticClass());
	for (AActor* Overlapped : InitialOverlaps)
	{
		HandleBeginOverlap(Zone, Overlapped, nullptr, 0, false, FHitResult());
	}
}

void AEREscapeZone::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(OtherActor);
	AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	if (!Player || !GameMode)
	{
		return;
	}

	if (GameMode->HasTreasure())
	{
		// 出口の光へ歩いて消える演出のあと、クリアになる
		GameMode->BeginEscape(Player, GetActorLocation() + WalkOffset);
	}
	else
	{
		Player->ShowMessage(FText::FromString(TEXT("宝を手に入れるまで、外へは出られない")));
	}
}
