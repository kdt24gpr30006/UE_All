// EmberRuins - プレイヤーコントローラー

#include "Ruins/Core/ERPlayerController.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/UI/ERTitleWidget.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Kismet/GameplayStatics.h"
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

	if (bCollapseShake)
	{
		// 崩壊中は、視点を細かく揺らす（平均はゼロなので向きはずれない）
		AddPitchInput(FMath::FRandRange(-0.25f, 0.25f));
		AddYawInput(FMath::FRandRange(-0.25f, 0.25f));
	}
}

void AERPlayerController::StartCollapseEffects()
{
	bCollapseShake = true;
	ShowMessage(FText::FromString(TEXT("遺跡が崩れ始めた！ 入口へ急げ")), 4.f);

	// 光を赤く変える
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.45f, 0.3f));
	}
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
	{
		It->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.3f, 0.15f));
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
