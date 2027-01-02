// EmberRuins - タイトル画面

#include "Ruins/UI/ERTitleWidget.h"
#include "Ruins/UI/ERUiStyle.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERRecordSave.h"
#include "Ruins/Core/ERTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	UTextBlock* MakeText(UWidgetTree* Tree, const TCHAR* Text, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}

	void AddRow(UVerticalBox* Box, UWidget* Child, float TopPadding)
	{
		UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Child);
		Slot->SetHorizontalAlignment(HAlign_Center);
		Slot->SetPadding(FMargin(0.f, TopPadding, 0.f, 0.f));
	}
}

TSharedRef<SWidget> UERTitleWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;

		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Backdrop->SetBrushColor(FLinearColor(0.02f, 0.015f, 0.01f, 0.92f));
		Backdrop->SetHorizontalAlignment(HAlign_Center);
		Backdrop->SetVerticalAlignment(VAlign_Center);
		UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
		BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BackdropSlot->SetOffsets(FMargin(0.f));

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Backdrop->SetContent(Column);

		AddRow(Column, MakeText(WidgetTree, TEXT("EMBER RUINS"), 72, FLinearColor(1.f, 0.62f, 0.2f)), 0.f);
		AddRow(Column, MakeText(WidgetTree, TEXT("灰の遺跡"), 28, FLinearColor(0.85f, 0.8f, 0.7f)), 6.f);
		AddRow(Column, MakeText(WidgetTree, TEXT("遺物を 3 つ集めて宝を手にし、崩れる遺跡から 90 秒以内に脱出せよ"), 18, FLinearColor::White), 40.f);

		const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
		const bool bCanContinue = Progress && Progress->HasCheckpoint();
		UButton* Start = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		Start->AddChild(MakeText(WidgetTree, bCanContinue ? TEXT("  つづきから  ") : TEXT("  はじめる  "), 26, FLinearColor::Black));
		Start->OnClicked.AddDynamic(this, &UERTitleWidget::HandleStartClicked);
		ERUi::StyleButton(Start);
		AddRow(Column, Start, 36.f);
		if (bCanContinue)
		{
			UButton* NewGame = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			NewGame->AddChild(MakeText(WidgetTree, TEXT("  はじめから  "), 20, FLinearColor::Black));
			NewGame->OnClicked.AddDynamic(this, &UERTitleWidget::HandleNewGameClicked);
			ERUi::StyleButton(NewGame);
			AddRow(Column, NewGame, 14.f);
		}

		AddRow(Column, MakeText(WidgetTree, TEXT("WASD: 移動　マウス: 視点　Space: ジャンプ　Shift: 走る（足音が大きい）　C: 忍び足（見つかりにくい）\nQ（長押し）: 小石を狙って投げる（音で気をそらす、当てて削る）　P: ポーズと設定"), 16, FLinearColor(0.7f, 0.7f, 0.7f)), 36.f);

		const UERRecordSave* Record = Progress ? Progress->LoadRecord() : nullptr;
		if (Record && Record->ClearCount > 0)
		{
			AddRow(Column, MakeText(WidgetTree, *FString::Printf(TEXT("最高ランク %s　最短 %s"), ERRankName(Record->BestScore), *ERFormatTime(Record->BestTime)), 18, FLinearColor(1.f, 0.75f, 0.2f)), 20.f);
		}
	}

	return Super::RebuildWidget();
}

void UERTitleWidget::HandleStartClicked()
{
	OnStart.Broadcast();
}

void UERTitleWidget::HandleNewGameClicked()
{
	OnNewGame.Broadcast();
}
