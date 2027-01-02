// EmberRuins - ゲームオーバー / クリア画面の基底

#include "Ruins/UI/ERResultWidget.h"
#include "Ruins/UI/ERUiStyle.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERRecordSave.h"
#include "Components/CanvasPanel.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/World.h"

void UERResultWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ArrangeTitle();
	AddRunResult();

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
			ERUi::StyleButton(TitleButton);
			ERUi::StyleButton(RestartButton);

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

void UERResultWidget::ArrangeTitle()
{
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!Canvas)
	{
		return;
	}
	for (UWidget* Child : Canvas->GetAllChildren())
	{
		UTextBlock* Title = Cast<UTextBlock>(Child);
		UCanvasPanelSlot* TitleSlot = Title ? Cast<UCanvasPanelSlot>(Title->Slot) : nullptr;
		if (TitleSlot)
		{
			FSlateFontInfo Font = Title->GetFont();
			Font.Size = 64;
			Title->SetFont(Font);
			Title->SetJustification(ETextJustify::Center);
			TitleSlot->SetAutoSize(true);
			TitleSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			TitleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			TitleSlot->SetPosition(FVector2D(0.f, -170.f));
		}
	}
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Shade->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	UCanvasPanelSlot* ShadeSlot = Canvas->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	ShadeSlot->SetOffsets(FMargin(0.f));
	ShadeSlot->SetZOrder(-10);
}

void UERResultWidget::AddRunResult()
{
	const AERGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AERGameMode>() : nullptr;
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	UCanvasPanel* Canvas = WidgetTree ? Cast<UCanvasPanel>(WidgetTree->RootWidget) : nullptr;
	if (!GameMode || !Progress || !Canvas || GameMode->GetPhase() != EERGamePhase::Cleared)
	{
		return;
	}
	const FERRunResult& Run = GameMode->GetResult();
	const UERRecordSave* Record = Progress->LoadRecord();

	auto AddText = [&](const FString& String, int32 Size, const FLinearColor& Color, const FVector2D& Position)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(String));
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetJustification(ETextJustify::Center);
		UCanvasPanelSlot* TextSlot = Canvas->AddChildToCanvas(Text);
		TextSlot->SetAutoSize(true);
		TextSlot->SetAnchors(FAnchors(0.5f, 1.f));
		TextSlot->SetAlignment(FVector2D(0.5f, 1.f));
		TextSlot->SetPosition(Position);
	};

	AddText(FString::Printf(TEXT("ランク %s（%d 点）%s"), ERRankName(Run.Score), Run.Score, Run.bNewBestScore ? TEXT("  自己ベスト！") : TEXT("")),
		44, FLinearColor(1.f, 0.75f, 0.2f), FVector2D(0.f, -130.f));
	AddText(FString::Printf(TEXT("時間 %s%s　　金貨 %d / %d　　倒れた回数 %d\nこれまでの最高: ランク %s　最短 %s"),
		*ERFormatTime(Run.Time), Run.bNewBestTime ? TEXT("（最短！）") : TEXT(""), Run.Coins, Run.TotalCoins, Run.Deaths,
		ERRankName(Record->BestScore), *ERFormatTime(Record->BestTime)),
		22, FLinearColor::White, FVector2D(0.f, -45.f));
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
