// EmberRuins - プレイヤーコントローラー（HUD と結果画面の管理）

#pragma once

#include "CoreMinimal.h"
#include "EmberRuinsPlayerController.h"
#include "Ruins/Core/ERTypes.h"
#include "ERPlayerController.generated.h"

class UERHudWidget;
class UERResultWidget;
class UUserWidget;

UCLASS()
class AERPlayerController : public AEmberRuinsPlayerController
{
	GENERATED_BODY()

public:
	/** HUD にメッセージを表示する */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowMessage(const FText& Message, float Duration = 2.5f);

	/** 画面を短時間揺らす（扉が開いた時、守護者に見つかった時など） */
	UFUNCTION(BlueprintCallable, Category = "Effects")
	void StartShake(float Duration, float Strength);

protected:
	/** HUD のクラス（WBP_Hud を設定する） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UERHudWidget> HudClass;

	/** ゲームオーバー画面のクラス */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UERResultWidget> GameOverClass;

	/** クリア画面のクラス */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UERResultWidget> ClearClass;

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void ShowTitle();
	void StartCollapseEffects();

	UFUNCTION()
	void HandleTitleStart();

	/** 崩壊中の画面揺れ */
	bool bCollapseShake = false;

	/** 一時的な画面揺れ */
	float ShakeTimeLeft = 0.f;
	float ShakeStrength = 0.f;

	UPROPERTY()
	TObjectPtr<UUserWidget> TitleWidget;

	/** 崩壊中に降る砂煙と破片 */
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> CollapseFx;

	/** 崩壊中ずっと鳴らすループ音 */
	UPROPERTY()
	TObjectPtr<class UAudioComponent> CollapseAudio;

	void EnsureHud();
	void BindHudToPawn();
	void ShowResult(TSubclassOf<UERResultWidget> WidgetClass);

	UFUNCTION()
	void HandlePhaseChanged(EERGamePhase NewPhase);

	UPROPERTY()
	TObjectPtr<UERHudWidget> Hud;

	UPROPERTY()
	TObjectPtr<UERResultWidget> ResultWidget;
};
