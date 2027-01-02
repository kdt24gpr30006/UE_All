// EmberRuins - プレイヤーコントローラー

#include "Ruins/Core/ERPlayerController.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/UI/ERTitleWidget.h"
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
		AddPitchInput(FMath::FRandRange(-Strength, Strength));
		AddYawInput(FMath::FRandRange(-Strength, Strength));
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
