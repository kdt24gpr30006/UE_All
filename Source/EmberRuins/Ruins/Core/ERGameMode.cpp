// EmberRuins - ゲームモード

#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AERGameMode::AERGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AERGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase != EERGamePhase::Collapsing)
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
