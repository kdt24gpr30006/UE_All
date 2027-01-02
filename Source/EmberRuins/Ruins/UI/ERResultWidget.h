// EmberRuins - ゲームオーバー / クリア画面の基底

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERResultWidget.generated.h"

class UButton;

/**
 * ゲームオーバーとクリアの画面で共通に使う。
 * 名前が一致するボタンを置くと、自動で動作が付く（どれも省略可）。
 *   RestartButton: 再開（現在のレベルを読み込み直す）
 */
UCLASS(abstract)
class UERResultWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RestartButton;

private:
	/** クリア画面に、時間・金貨・ランク・自己ベストを表示する */
	void AddRunResult();

	/** 見出しを中央にそろえ、背景を暗くして文字を読みやすくする */
	void ArrangeTitle();

	UFUNCTION()
	void HandleRestartClicked();

	UFUNCTION()
	void HandleTitleClicked();
};
