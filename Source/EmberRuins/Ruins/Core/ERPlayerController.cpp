// EmberRuins - プレイヤーコントローラー

#include "Ruins/Core/ERPlayerController.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/UI/ERTitleWidget.h"
#include "Ruins/UI/ERPauseWidget.h"
#include "Ruins/Core/ERRecordSave.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/AI/ERGuardianController.h"
#include "AudioDevice.h"
#include "Ruins/Core/ERGameInstance.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"

void AERPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalPlayerController())
	{
		return;
	}

	LoadSettings();
	EnsureHud();
	BindHudToPawn();

	if (AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>())
	{
		GameMode->OnPhaseChanged.AddUniqueDynamic(this, &AERPlayerController::HandlePhaseChanged);
	}

	ShowTitle();
}

void AERPlayerController::ShowTitle()
{
	UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (!Progress || Progress->bTitleShown)
	{
		// 再開時は、結果画面で変えた入力モードとポーズを確実にゲーム用へ戻す
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		UGameplayStatics::SetGamePaused(this, false);
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		return;
	}
	Progress->bTitleShown = true;

	TitleWidget = CreateWidget<UERTitleWidget>(this, UERTitleWidget::StaticClass());
	if (UERTitleWidget* Title = Cast<UERTitleWidget>(TitleWidget))
	{
		Title->OnStart.AddDynamic(this, &AERPlayerController::HandleTitleStart);
		Title->OnNewGame.AddDynamic(this, &AERPlayerController::HandleTitleNewGame);
		Title->AddToViewport(20);

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(Title->TakeWidget());
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
		UGameplayStatics::SetGamePaused(this, true);
	}
}

void AERPlayerController::HandleTitleStart()
{
	if (TitleWidget)
	{
		TitleWidget->RemoveFromParent();
		TitleWidget = nullptr;
	}

	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	UGameplayStatics::SetGamePaused(this, false);
}

void AERPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	UpdateMusic(DeltaTime);
	if (WasInputKeyJustPressed(EKeys::P) || WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Right))
	{
		ERPause();
		return;
	}

	float Strength = 0.f;
	if (bCollapseShake)
	{
		// 残り 30 秒を切ったら、揺れを強めていく
		const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
		const float Remaining = GameMode ? GameMode->GetCollapseRemaining() : 90.f;
		Strength = FMath::GetMappedRangeValueClamped(FVector2f(0.f, 30.f), FVector2f(0.42f, 0.25f), Remaining);
	}
	if (ShakeTimeLeft > 0.f)
	{
		ShakeTimeLeft -= DeltaTime;
		Strength = FMath::Max(Strength, ShakeStrength);
	}

	if (Strength > 0.f)
	{
		// 視点を細かく揺らす（平均はゼロなので向きはずれない）
		// （視点の速さの設定には影響されないよう、基底クラスを直接呼ぶ）
		Strength *= ShakeScale;
		Super::AddPitchInput(FMath::FRandRange(-Strength, Strength));
		Super::AddYawInput(FMath::FRandRange(-Strength, Strength));
	}
}

void AERPlayerController::StartShake(float Duration, float Strength)
{
	ShakeTimeLeft = FMath::Max(ShakeTimeLeft, Duration);
	ShakeStrength = FMath::Max(Strength, 0.f);
}

void AERPlayerController::StartCollapseEffects()
{
	bCollapseShake = true;
	// 崩壊の音は、ゲームが終わるまでループさせる
	if (!CollapseAudio)
	{
		if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, TEXT("/Game/EmberRuins/Audio/SW_Collapse.SW_Collapse")))
		{
			Wave->bLooping = true;
			CollapseAudio = UGameplayStatics::SpawnSound2D(this, Wave, 0.8f);
		}
	}

	if (GetPawn() && !CollapseFx)
	{
		if (UNiagaraSystem* Debris = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/EmberRuins/FX/N_Collapse.N_Collapse")))
		{
			CollapseFx = UNiagaraFunctionLibrary::SpawnSystemAttached(
				Debris, GetPawn()->GetRootComponent(), NAME_None, FVector(0.f, 0.f, 250.f),
				FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
		}
	}
	ShowMessage(FText::FromString(TEXT("遺跡が崩れ始めた！ 道が変わっている。入口へ急げ")), 5.f);

	// 光を赤く変える
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.45f, 0.3f));
	}
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("ERKeepColor")))
		{
			It->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.3f, 0.15f));
		}
	}
}

void AERPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (IsLocalPlayerController())
	{
		EnsureHud();
		BindHudToPawn();
	}
}

void AERPlayerController::ShowMessage(const FText& Message, float Duration)
{
	if (Hud)
	{
		Hud->ShowMessage(Message, Duration);
	}
}

void AERPlayerController::EnsureHud()
{
	if (!Hud && HudClass)
	{
		Hud = CreateWidget<UERHudWidget>(this, HudClass);
		if (Hud)
		{
			Hud->AddToViewport(0);
		}
	}
}

void AERPlayerController::BindHudToPawn()
{
	if (Hud)
	{
		if (AERPlayerCharacter* PlayerPawn = Cast<AERPlayerCharacter>(GetPawn()))
		{
			Hud->BindToPlayer(PlayerPawn);
		}
	}
}

void AERPlayerController::HandlePhaseChanged(EERGamePhase NewPhase)
{
	if (NewPhase == EERGamePhase::Collapsing)
	{
		StartCollapseEffects();
		return;
	}

	bCollapseShake = false;
	if (CollapseAudio)
	{
		CollapseAudio->FadeOut(0.6f, 0.f);
		CollapseAudio = nullptr;
	}
	if (CollapseFx)
	{
		CollapseFx->DestroyComponent();
		CollapseFx = nullptr;
	}

	if (NewPhase == EERGamePhase::GameOver)
	{
		ShowResult(GameOverClass);
	}
	else if (NewPhase == EERGamePhase::Cleared)
	{
		ShowResult(ClearClass);
	}
}

void AERPlayerController::ShowResult(TSubclassOf<UERResultWidget> WidgetClass)
{
	// 画面は 1 回だけ表示する
	if (ResultWidget || !WidgetClass)
	{
		return;
	}

	ResultWidget = CreateWidget<UERResultWidget>(this, WidgetClass);
	if (ResultWidget)
	{
		ResultWidget->AddToViewport(10);

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(ResultWidget->TakeWidget());
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
	}
}

void AERPlayerController::ERPause()
{
	const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	if (PauseWidget || TitleWidget || ResultWidget || !GameMode || GameMode->IsEscaping())
	{
		return;
	}
	if (AERPlayerCharacter* Hero = Cast<AERPlayerCharacter>(GetPawn()))
	{
		Hero->CancelAim();
	}
	PauseWidget = CreateWidget<UERPauseWidget>(this, UERPauseWidget::StaticClass());
	PauseWidget->AddToViewport(15);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PauseWidget->TakeWidget());
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
	UGameplayStatics::SetGamePaused(this, true);
}

void AERPlayerController::ClosePause()
{
	if (!PauseWidget)
	{
		return;
	}
	SaveSettings();
	PauseWidget->RemoveFromParent();
	PauseWidget = nullptr;
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	FlushPressedKeys();
	UGameplayStatics::SetGamePaused(this, false);
}

void AERPlayerController::RestartFromPause(bool bToTitle)
{
	ClosePause();
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		Progress->bTitleShown = !bToTitle;
	}
	if (AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>())
	{
		GameMode->RestartGame();
	}
}

void AERPlayerController::HandleTitleNewGame()
{
	// セーブを消し、レベルを読み込み直して最初の状態にする（タイトルは出し直さない）
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		Progress->DeleteSave();
	}
	HandleTitleStart();
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void AERPlayerController::AddYawInput(float Val)
{
	Super::AddYawInput(Val * LookSensitivity);
}

void AERPlayerController::AddPitchInput(float Val)
{
	Super::AddPitchInput(Val * LookSensitivity);
}

void AERPlayerController::SetSettings(float NewSensitivity, float NewVolume, float NewShakeScale)
{
	LookSensitivity = FMath::Clamp(NewSensitivity, 0.1f, 5.f);
	Volume = FMath::Clamp(NewVolume, 0.f, 1.f);
	ShakeScale = FMath::Clamp(NewShakeScale, 0.f, 1.f);
	if (FAudioDeviceHandle Device = GetWorld()->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(Volume);
	}
}

void AERPlayerController::LoadSettings()
{
	if (const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		const UERRecordSave* Record = Progress->LoadRecord();
		SetSettings(Record->LookSensitivity, Record->Volume, Record->ShakeScale);
	}
}

void AERPlayerController::SaveSettings() const
{
	if (const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		UERRecordSave* Record = Progress->LoadRecord();
		Record->LookSensitivity = LookSensitivity;
		Record->Volume = Volume;
		Record->ShakeScale = ShakeScale;
		Progress->SaveRecord(Record);
	}
}

UAudioComponent* AERPlayerController::StartMusic(const TCHAR* Name)
{
	USoundWave* Wave = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/EmberRuins/Audio/%s.%s"), Name, Name));
	if (!Wave)
	{
		return nullptr;
	}
	Wave->bLooping = true;
	return UGameplayStatics::SpawnSound2D(this, Wave, 0.01f, 1.f, 0.f, nullptr, false, false);
}

void AERPlayerController::UpdateMusic(float DeltaTime)
{
	const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	const EERGamePhase Phase = GameMode ? GameMode->GetPhase() : EERGamePhase::Playing;
	const bool bFinished = Phase == EERGamePhase::GameOver || Phase == EERGamePhase::Cleared;
	bool bTense = Phase == EERGamePhase::Collapsing;
	if (!bTense && !bFinished)
	{
		for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
		{
			const AERGuardianController* Brain = Cast<AERGuardianController>(It->GetController());
			bTense |= Brain && Brain->GetState() == EERGuardianState::Chasing;
		}
	}

	// 緊迫した曲は素早く入り、ゆっくり抜ける
	ExploreLevel = FMath::FInterpConstantTo(ExploreLevel, bFinished ? 0.f : (bTense ? 0.1f : 0.45f), DeltaTime, 0.4f);
	TensionLevel = FMath::FInterpConstantTo(TensionLevel, bTense ? 0.5f : 0.f, DeltaTime, bTense ? 1.2f : 0.2f);

	auto Apply = [this](TObjectPtr<UAudioComponent>& Music, const TCHAR* Name, float Level)
	{
		if (Level > 0.01f)
		{
			if (!Music)
			{
				Music = StartMusic(Name);
			}
			if (Music)
			{
				Music->SetVolumeMultiplier(Level);
			}
		}
		else if (Music)
		{
			Music->Stop();
			Music->DestroyComponent();
			Music = nullptr;
		}
	};
	Apply(ExploreMusic, TEXT("MU_Explore"), ExploreLevel);
	Apply(TensionMusic, TEXT("MU_Tension"), TensionLevel);
}
