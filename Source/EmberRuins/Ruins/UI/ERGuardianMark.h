// EmberRuins - 守護者の頭の上に出す印（？ ！、警戒ゲージ、体力ゲージ）

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGuardianMark.generated.h"

UCLASS()
class UERGuardianMark : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Suspicion と Hp は 0..1 */
	void Refresh(EERGuardianState State, float Suspicion, float Hp);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<class UTextBlock> MarkText;
	UPROPERTY()
	TObjectPtr<class UProgressBar> SuspicionBar;
	UPROPERTY()
	TObjectPtr<class UProgressBar> HpBar;
};
