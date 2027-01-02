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

	/** ポーズ画面を開く（P / Esc / ゲームパッドのスタート。コンソールからは ERPause） */
	UFUNCTION(Exec)
	void ERPause();

	/** ポーズ画面を閉じ、設定を保存して再開する */
	void ClosePause();

	/** ポーズ画面から、最後の灯火へ戻る（bToTitle ならタイトル画面を出す） */
	void RestartFromPause(bool bToTitle);

	float GetLookSensitivity() const { return LookSensitivity; }
	float GetVolume() const { return Volume; }
	float GetShakeScale() const { return ShakeScale; }
	void SetSettings(float NewSensitivity, float NewVolume, float NewShakeScale);

	virtual void AddYawInput(float Val) override;
	virtual void AddPitchInput(float Val) override;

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
	void LoadSettings();
	void SaveSettings() const;

	/** BGM: 普段は探索の曲、追われている時と崩壊中は緊迫した曲へ、なめらかに切り替える */
	void UpdateMusic(float DeltaTime);

	/** 曲を 1 本、音量 0 から用意する */
	class UAudioComponent* StartMusic(const TCHAR* Name);

	UFUNCTION()
	void HandleTitleNewGame();

	float LookSensitivity = 1.f;
	float Volume = 1.f;
	float ShakeScale = 1.f;

	UPROPERTY()
	TObjectPtr<class UERPauseWidget> PauseWidget;

	UPROPERTY()
	TObjectPtr<class UAudioComponent> ExploreMusic;

	UPROPERTY()
	TObjectPtr<class UAudioComponent> TensionMusic;

	float ExploreLevel = 0.f;
	float TensionLevel = 0.f;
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
