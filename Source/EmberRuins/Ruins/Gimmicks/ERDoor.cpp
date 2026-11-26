// EmberRuins - 扉

#include "Ruins/Gimmicks/ERDoor.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AERDoor::AERDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Pivot);
	// 蝶番を原点にするため、扉の板を +Y 方向へずらして置く（20 x 200 x 300 cm）
	DoorMesh->SetRelativeLocation(FVector(0.f, 100.f, 150.f));
	DoorMesh->SetRelativeScale3D(FVector(0.2f, 2.f, 3.f));

	// 仮の見た目（BP 側で差し替える）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		DoorMesh->SetStaticMesh(CubeMesh.Object);
	}

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetBoxExtent(FVector(220.f, 220.f, 150.f));
	Trigger->SetRelativeLocation(FVector(0.f, 100.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
}

void AERDoor::BeginPlay()
{
	Super::BeginPlay();

	// 再読み込み後は、開けた扉を開いた状態にする
	if (const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (!DoorId.IsNone() && Progress->OpenedDoorIds.Contains(DoorId))
		{
			bOpen = true;
			CurrentYaw = OpenYaw;
			Pivot->SetRelativeRotation(FRotator(0.f, CurrentYaw, 0.f));
		}
	}

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AERDoor::HandleBeginOverlap);

	// すでに重なっている状態で始まった場合も処理する
	TArray<AActor*> InitialOverlaps;
	Trigger->GetOverlappingActors(InitialOverlaps, AERPlayerCharacter::StaticClass());
	for (AActor* Overlapped : InitialOverlaps)
	{
		HandleBeginOverlap(Trigger, Overlapped, nullptr, 0, false, FHitResult());
	}
}

void AERDoor::Open()
{
	if (bOpen)
	{
		return;
	}

	bOpen = true;

	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (!DoorId.IsNone())
		{
			Progress->OpenedDoorIds.Add(DoorId);
		}
	}

	SetActorTickEnabled(true);

	// 扉が動く間、画面を少し揺らす
	if (AERPlayerController* Controller = Cast<AERPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		Controller->StartShake(0.8f, 0.3f);
		ERSfx::Play(this, TEXT("SW_Door"));

		// 扉の根元から埃を舞い上げる（0.8 秒で止める）
		if (UNiagaraSystem* Dust = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/EmberRuins/FX/N_Dust.N_Dust")))
		{
			UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				this, Dust, GetActorLocation() + FVector(0.f, 100.f, 20.f));
			if (Fx)
			{
				FTimerHandle Handle;
				GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Fx, [Fx]() { Fx->Deactivate(); }), 0.8f, false);
			}
		}
	}

	OnOpenedBP();
}

void AERDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float TargetYaw = bOpen ? OpenYaw : 0.f;
	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaSeconds, OpenSpeed);
	Pivot->SetRelativeRotation(FRotator(0.f, CurrentYaw, 0.f));

	if (FMath::IsNearlyEqual(CurrentYaw, TargetYaw, 0.1f))
	{
		CurrentYaw = TargetYaw;
		Pivot->SetRelativeRotation(FRotator(0.f, CurrentYaw, 0.f));
		SetActorTickEnabled(false);
	}
}

void AERDoor::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AERPlayerCharacter* Player = Cast<AERPlayerCharacter>(OtherActor);
	if (!Player || bOpen || RequiredKey == EERKeyType::None)
	{
		return;
	}

	if (Player->GetInventory()->HasKey(RequiredKey))
	{
		Open();
	}
	else
	{
		Player->ShowMessage(FText::FromString(FString::Printf(TEXT("%s の鍵が必要だ"), *ERKeyDisplayName(RequiredKey))));
	}
}
