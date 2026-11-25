// EmberRuins - プレイヤーコントローラー

#include "Ruins/Core/ERPlayerController.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/UI/ERResultWidget.h"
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
