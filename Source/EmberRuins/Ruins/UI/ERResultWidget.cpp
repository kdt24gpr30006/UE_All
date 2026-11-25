// EmberRuins - ゲームオーバー / クリア画面の基底

#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/World.h"

void UERResultWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &UERResultWidget::HandleRestartClicked);

		// 「タイトルへ」ボタンを、再開ボタンの隣に実行時に足す
		if (UPanelWidget* Parent = RestartButton->GetParent())
		{
			UButton* TitleButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(FText::FromString(TEXT("タイトルへ")));
			Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
			TitleButton->AddChild(Label);
			TitleButton->OnClicked.AddDynamic(this, &UERResultWidget::HandleTitleClicked);
			UPanelSlot* NewSlot = Parent->AddChild(TitleButton);

			// キャンバス上なら、再開ボタンの真下に並べる
			UCanvasPanelSlot* NewCanvasSlot = Cast<UCanvasPanelSlot>(NewSlot);
			UCanvasPanelSlot* RestartSlot = Cast<UCanvasPanelSlot>(RestartButton->Slot);
			if (NewCanvasSlot && RestartSlot)
			{
				NewCanvasSlot->SetAnchors(RestartSlot->GetAnchors());
				NewCanvasSlot->SetAlignment(RestartSlot->GetAlignment());
				NewCanvasSlot->SetSize(RestartSlot->GetSize());
				NewCanvasSlot->SetPosition(RestartSlot->GetPosition() + FVector2D(0.0, RestartSlot->GetSize().Y + 16.0));
			}
		}
	}
}

void UERResultWidget::HandleTitleClicked()
{
	// タイトルを再表示させてから、新規で読み込み直す
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		Progress->bTitleShown = false;
		Progress->DeleteSave();
	}
	HandleRestartClicked();
}

void UERResultWidget::HandleRestartClicked()
{
	if (AERGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AERGameMode>() : nullptr)
	{
		GameMode->RestartGame();
	}
}
