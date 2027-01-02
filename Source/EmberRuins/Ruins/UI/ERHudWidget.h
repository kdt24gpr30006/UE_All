// EmberRuins - HUD（体力、鍵、遺物、崩壊タイマー）

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERHudWidget.generated.h"

class UProgressBar;
class UTextBlock;
class AERPlayerCharacter;

/**
 * 基底クラス。見た目は、このクラスを継承したウィジェット BP で作る。
 * 名前が一致するウィジェットを置くと、自動的に表示が更新される（どれも省略可）。
 *   HealthBar: ProgressBar / RelicText: TextBlock / KeysText: TextBlock / TimerText: TextBlock
 */
UCLASS(abstract)
class UERHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** プレイヤーの体力と所持品の変化を購読する */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void BindToPlayer(AERPlayerCharacter* Player);

	/** 画面中央付近にメッセージを一定時間表示する（MessageText がある場合） */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ShowMessage(const FText& Message, float Duration = 2.5f);

	/** 体力が変化した時（見た目の演出用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnHealthChangedBP(float CurrentHp, float MaxHp);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RelicText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KeysText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MessageText;

	/** スタミナゲージ。ウィジェット BP に無ければ、体力ゲージの下にコードで作る */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> StaminaBar;

private:
	void ClearMessage();

	/** 警戒の表示を更新する（最も警戒している守護者に合わせる） */
	void UpdateAlert();

	/** 進み具合に合わせて、次にすることを返す */
	FString GetObjective() const;

	/** 鍵、金貨、小石の表示を更新する */
	void UpdateItems();
	FString ItemsShown;

	/** 画面の中央からの位置を指定して、文字を足す */
	UTextBlock* AddCenterText(class UCanvasPanel* Canvas, float OffsetY, int32 Size);

	UPROPERTY()
	TObjectPtr<UTextBlock> AlertText;

	UPROPERTY()
	TObjectPtr<UProgressBar> AlertBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> SneakText;

	/** 守護者の攻撃の名前（床の予告と同時に出す） */
	UPROPERTY()
	TObjectPtr<UTextBlock> AttackText;

	/** 小石を狙っている間の照準と、操作の説明 */
	UPROPERTY()
	TObjectPtr<UTextBlock> AimText;

	UPROPERTY()
	TObjectPtr<UTextBlock> AimHelpText;

	/** 崩壊前のタイマー文字の色（残り 30 秒で赤くするため覚えておく） */
	FSlateColor TimerColor;

	FTimerHandle MessageTimer;

	UFUNCTION()
	void HandleHealthChanged(float CurrentHp, float MaxHp);

	UFUNCTION()
	void HandleInventoryChanged();

	UPROPERTY()
	TObjectPtr<AERPlayerCharacter> BoundPlayer;
};
