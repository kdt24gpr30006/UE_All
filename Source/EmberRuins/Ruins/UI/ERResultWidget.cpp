// EmberRuins - ゲームオーバー / クリア画面の基底

#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/Core/ERGameMode.h"
#include "Components/Button.h"
#include "Engine/World.h"

void UERResultWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &UERResultWidget::HandleRestartClicked);
	}
}

void UERResultWidget::HandleRestartClicked()
{
	if (AERGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AERGameMode>() : nullptr)
	{
		GameMode->RestartGame();
	}
}
