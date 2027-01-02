// EmberRuins - 守護者の頭の上に出す印

#include "Ruins/UI/ERGuardianMark.h"
#include "Ruins/UI/ERUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

TSharedRef<SWidget> UERGuardianMark::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		WidgetTree->RootWidget = Column;

		MarkText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FSlateFontInfo Font = MarkText->GetFont();
		Font.Size = 48;
		MarkText->SetFont(Font);
		MarkText->SetShadowOffset(FVector2D(2.f, 2.f));
		MarkText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		Column->AddChildToVerticalBox(MarkText)->SetHorizontalAlignment(HAlign_Center);

		auto AddBar = [this, Column](float Width, float Height, const FLinearColor& Color)
		{
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Box->SetWidthOverride(Width);
			Box->SetHeightOverride(Height);
			UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
			ERUi::StyleBar(Bar, Color);
			Box->AddChild(Bar);
			UVerticalBoxSlot* BarSlot = Column->AddChildToVerticalBox(Box);
			BarSlot->SetHorizontalAlignment(HAlign_Center);
			BarSlot->SetPadding(FMargin(0.f, 3.f, 0.f, 0.f));
			return Bar;
		};
		SuspicionBar = AddBar(70.f, 7.f, FLinearColor(1.f, 0.75f, 0.1f));
		HpBar = AddBar(110.f, 10.f, FLinearColor(0.85f, 0.16f, 0.1f));
		Refresh(EERGuardianState::Patrolling, 0.f, 1.f);
	}
	return Super::RebuildWidget();
}

void UERGuardianMark::Refresh(EERGuardianState State, float Suspicion, float Hp)
{
	if (!MarkText || !SuspicionBar || !HpBar)
	{
		return;
	}
	auto Show = [](UWidget* Widget, bool bShow) { Widget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed); };
	const bool bChased = State == EERGuardianState::Chasing;
	const bool bWary = !bChased && Suspicion > 0.01f;

	Show(MarkText, bChased || bWary || State == EERGuardianState::Searching);
	MarkText->SetText(FText::FromString(bChased ? TEXT("！") : TEXT("？")));
	MarkText->SetColorAndOpacity(FSlateColor(bChased ? FLinearColor(1.f, 0.12f, 0.05f) : FLinearColor(1.f, 0.75f, 0.1f)));
	Show(SuspicionBar, bWary);
	SuspicionBar->SetPercent(Suspicion);
	// 体力は、追われている時と、削った後に出す
	Show(HpBar, bChased || Hp < 1.f);
	HpBar->SetPercent(Hp);
}
