// EmberRuins - タイトル画面（ウィジェットはすべて C++ で組み立てる）

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERTitleWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEROnTitleStart);

UCLASS()
class UERTitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 「はじめる」が押された時 */
	UPROPERTY(BlueprintAssignable, Category = "Title")
	FEROnTitleStart OnStart;

	/** 「はじめから」が押された時（続きのセーブがある場合だけ出る） */
	UPROPERTY(BlueprintAssignable, Category = "Title")
	FEROnTitleStart OnNewGame;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleNewGameClicked();
};
