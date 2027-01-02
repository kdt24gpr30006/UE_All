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
	virtual void BeginPlay() override;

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

	/** 脱出の演出中か */
	bool IsEscaping() const { return bEscaping; }

	/** 脱出演出を始め、終わったらクリアにする（出口の光へ歩いて消える） */
	void BeginEscape(class AERPlayerCharacter* Player, const FVector& WalkTarget);

	/** 脱出演出の長さ（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Phase", meta = (ClampMin = "0.5"))
	float EscapeDuration = 2.2f;

	/** レベル内の古代の金貨の総数 */
	int32 GetTotalCoins() const { return TotalCoins; }

	/** クリア時の成績（Cleared になってから有効） */
	const FERRunResult& GetResult() const { return Result; }

	/** 評価: この秒数以内のクリアなら、時間の点は満点 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score")
	float ParTime = 420.f;

	/** 評価: この秒数以上かかると、時間の点は 0 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Score")
	float SlowTime = 1200.f;

	/** 崩壊中の落石の間隔（秒）。始まりと、残り時間が尽きる頃 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Collapse", meta = (ClampMin = "0.2"))
	float RockIntervalStart = 3.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Collapse", meta = (ClampMin = "0.2"))
	float RockIntervalEnd = 1.6f;

	/**
	 * 現在のレベルを読み込み直して再開する。
	 * クリア後は新規開始（セーブを削除）、死亡後は最後の灯火から（無ければ最初から）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Phase")
	void RestartGame();

private:
	/** 崩壊の時に増やす守護者の種類 */
	UPROPERTY()
	TSubclassOf<class AERGuardian> GuardianClass;

	/**
	 * 崩壊で帰り道を変える（アクタのタグで指定）。
	 *   ERCollapseBlock: 崩壊後に現れて道を塞ぐ（最初は隠れている）
	 *   ERCollapseOpen : 崩壊後に消えて近道ができる
	 *   ERAmbush       : 崩壊後に、この位置へ守護者が 1 体増える
	 */
	void ApplyCollapseChanges();

	/** プレイヤーの行く先へ落石を起こす */
	void DropRock();

	/** 得点を計算し、自己ベストを更新する */
	void FinishRun();

	FERRunResult Result;
	int32 TotalCoins = 0;
	float RockWait = 2.5f;

	bool bEscaping = false;
	FTimerHandle EscapeTimer;

	float FpsTime = 0.f;
	int32 FpsFrames = 0;
	float FpsMaxDelta = 0.f;

	EERGamePhase Phase = EERGamePhase::Playing;
	bool bTreasureTaken = false;
	float CollapseRemaining = 90.f;
};
