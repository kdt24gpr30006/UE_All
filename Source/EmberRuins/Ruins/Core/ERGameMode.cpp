// EmberRuins - ゲームモード

#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/LightComponent.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"

AERGameMode::AERGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

// アクタの表示/非表示（ライトも含めて切り替える）
static void ERSetActorShown(AActor* Actor, bool bShown)
{
	Actor->SetActorHiddenInGame(!bShown);
	Actor->SetActorEnableCollision(bShown);
	TArray<ULightComponent*> Lights;
	Actor->GetComponents<ULightComponent>(Lights);
	for (ULightComponent* Light : Lights)
	{
		Light->SetVisibility(bShown);
	}
}

void AERGameMode::BeginPlay()
{
	Super::BeginPlay();

	// 崩壊後に現れる物（障害物、出口の光など）は、最初は隠しておく
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ERCollapseBlock")))
		{
			ERSetActorShown(*It, false);
		}
	}
}

void AERGameMode::ApplyCollapseChanges()
{
	const AERGuardian* Template = nullptr;
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		Template = *It;
		break;
	}

	TArray<AActor*> Ambush;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ERCollapseBlock")))
		{
			ERSetActorShown(*It, true);
		}
		else if (It->ActorHasTag(TEXT("ERCollapseOpen")))
		{
			ERSetActorShown(*It, false);
		}
		else if (It->ActorHasTag(TEXT("ERAmbush")))
		{
			Ambush.Add(*It);
		}
	}

	if (!Template)
	{
		return;
	}
	for (AActor* Point : Ambush)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		GetWorld()->SpawnActor<AERGuardian>(Template->GetClass(), Point->GetActorLocation() + FVector(0.f, 0.f, 100.f), Point->GetActorRotation(), Params);
	}
}

void AERGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 5 秒ごとに平均フレームレートをログへ出す（性能確認用）
	FpsTime += DeltaSeconds;
	++FpsFrames;
	if (FpsTime >= 5.f)
	{
		UE_LOG(LogTemp, Log, TEXT("EmberRuins: FPS avg %.1f, longest frame %.1f ms"), FpsFrames / FpsTime, FpsMaxDelta * 1000.f);
		FpsTime = 0.f;
		FpsFrames = 0;
		FpsMaxDelta = 0.f;
	}
	FpsMaxDelta = FMath::Max(FpsMaxDelta, DeltaSeconds);

	if (Phase != EERGamePhase::Collapsing || bEscaping)
	{
		return;
	}

	CollapseRemaining = FMath::Max(0.f, CollapseRemaining - DeltaSeconds);
	if (CollapseRemaining <= 0.f)
	{
		// 時間切れ（ゲームオーバー後は SetPhase が以降の変更を無視する）
		SetPhase(EERGamePhase::GameOver);
	}
}

void AERGameMode::SetPhase(EERGamePhase NewPhase)
{
	// 終了状態からは戻らない（死亡処理やクリア処理の二重実行を防ぐ）
	if (Phase == NewPhase || Phase == EERGamePhase::GameOver || Phase == EERGamePhase::Cleared)
	{
		return;
	}

	Phase = NewPhase;
	OnPhaseChanged.Broadcast(Phase);
}

void AERGameMode::NotifyPlayerDied()
{
	SetPhase(EERGamePhase::GameOver);
}

void AERGameMode::BeginEscape(AERPlayerCharacter* Player, const FVector& WalkTarget)
{
	if (bEscaping || Phase != EERGamePhase::Collapsing || !Player)
	{
		return;
	}

	bEscaping = true;
	Player->StartEscapeSequence(WalkTarget, EscapeDuration);

	GetWorldTimerManager().SetTimer(EscapeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// 白い画面から結果画面へ戻していく
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.8f, FLinearColor::White, false, false);
			}
		}
		NotifyEscaped();
	}), EscapeDuration, false);
}

void AERGameMode::NotifyEscaped()
{
	SetPhase(EERGamePhase::Cleared);
}

void AERGameMode::NotifyTreasureTaken()
{
	if (bTreasureTaken)
	{
		return;
	}

	bTreasureTaken = true;
	CollapseRemaining = CollapseDuration;
	ApplyCollapseChanges();
	SetPhase(EERGamePhase::Collapsing);
}

void AERGameMode::RestartGame()
{
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (Phase == EERGamePhase::Cleared)
		{
			// クリア後は新規開始
			Progress->DeleteSave();
		}
		else
		{
			// 死亡後は最後の灯火から（セーブが無ければ最初から）
			Progress->LoadProgress();
		}
	}

	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
