// EmberRuins - ゲームモード

#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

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
	SetPhase(EERGamePhase::Collapsing);
}

void AERGameMode::RestartGame()
{
	// セーブ/ロード（M3）を入れるまでは、最初からやり直す
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		Progress->ResetProgress();
	}

	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
