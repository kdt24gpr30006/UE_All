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
	AERGameMode();

	virtual void Tick(float DeltaSeconds) override;

	/** 崩壊開始から時間切れまでの秒数 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "1"))
	float CollapseDuration = 90.f;

	/** 崩壊の残り時間（崩壊前は CollapseDuration） */
	UFUNCTION(BlueprintPure, Category = "Phase")
	float GetCollapseRemaining() const { return CollapseRemaining; }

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

	/**
	 * 現在のレベルを読み込み直して再開する。
	 * クリア後は新規開始（セーブを削除）、死亡後は最後の灯火から（無ければ最初から）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void RestartGame();

private:
	float FpsTime = 0.f;
	int32 FpsFrames = 0;
	float FpsMaxDelta = 0.f;

	EERGamePhase Phase = EERGamePhase::Playing;
	bool bTreasureTaken = false;
	float CollapseRemaining = 90.f;
};
