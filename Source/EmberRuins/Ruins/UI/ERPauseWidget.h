// EmberRuins - ポーズ画面（再開、やり直し、設定）

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERPauseWidget.generated.h"

class USlider;
class UTextBlock;

/** ウィジェットはすべて C++ で組み立てる。動作は AERPlayerController に任せる */
UCLASS()
class UERPauseWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	USlider* AddSlider(class UVerticalBox* Column, const TCHAR* Name, float Value);
	class UButton* AddButton(class UVerticalBox* Column, const TCHAR* Text);

	UFUNCTION()
	void HandleResume();

	UFUNCTION()
	void HandleRetry();

	UFUNCTION()
	void HandleTitle();

	UFUNCTION()
	void HandleSettingChanged(float Value);

	UPROPERTY()
	TObjectPtr<USlider> SensitivitySlider;

	UPROPERTY()
	TObjectPtr<USlider> VolumeSlider;

	UPROPERTY()
	TObjectPtr<USlider> ShakeSlider;
};
