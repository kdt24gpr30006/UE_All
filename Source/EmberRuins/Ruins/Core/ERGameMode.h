// EmberRuins - ゲームモード（フェーズ管理）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGameMode.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEROnPhaseChanged, EERGamePhase, NewPhase);

/**
 * ゲームの進行フェーズ（Playing / Collapsing / GameOver / Cleared）を管理する。
 */
UCLASS()
class AERGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** フェーズが変化した時 */
	UPROPERTY(BlueprintAssignable, Category = "Phase")
	FEROnPhaseChanged OnPhaseChanged;

	UFUNCTION(BlueprintPure, Category = "Phase")
	EERGamePhase GetPhase() const { return Phase; }

	/** フェーズを変更する。GameOver と Cleared からは他のフェーズへ戻らない */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void SetPhase(EERGamePhase NewPhase);

	/** プレイヤーが死亡した（二重呼び出しは無視される） */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void NotifyPlayerDied();

	/** 脱出地点に到達した */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void NotifyEscaped();

	/** 宝を取得した（崩壊フェーズへ移る） */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void NotifyTreasureTaken();

	UFUNCTION(BlueprintPure, Category = "Phase")
	bool HasTreasure() const { return bTreasureTaken; }

	/** 進行状況を初期化し、現在のレベルを読み込み直して最初から始める */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void RestartGame();

private:
	EERGamePhase Phase = EERGamePhase::Playing;
	bool bTreasureTaken = false;
};
