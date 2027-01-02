// EmberRuins - 画面の部品（ボタン、ゲージ）の見た目をそろえる

#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

namespace ERUi
{
	/** 焦げ茶の地に橙の縁。選ぶと明るくなる */
	inline void StyleButton(UButton* Button)
	{
		if (!Button)
		{
			return;
		}
		const FLinearColor Ember(1.f, 0.5f, 0.12f);
		FButtonStyle Style = Button->GetStyle();
		Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.03f, 0.02f, 0.95f), 6.f, Ember * 0.45f, 1.5f));
		Style.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.3f, 0.12f, 0.03f, 1.f), 6.f, Ember, 2.5f));
		Style.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.55f, 0.24f, 0.05f, 1.f), 6.f, Ember, 2.5f));
		Style.SetNormalPadding(FMargin(14.f, 7.f));
		Style.SetPressedPadding(FMargin(14.f, 9.f, 14.f, 5.f));
		Button->SetStyle(Style);
		if (UTextBlock* Label = Cast<UTextBlock>(Button->GetChildAt(0)))
		{
			Label->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.88f, 0.7f)));
			Label->SetJustification(ETextJustify::Center);
		}
	}

	/** 角の丸い、暗い地のゲージ */
	inline void StyleBar(UProgressBar* Bar, const FLinearColor& Fill)
	{
		if (!Bar)
		{
			return;
		}
		FProgressBarStyle Style = Bar->GetWidgetStyle();
		Style.SetBackgroundImage(FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.01f, 0.75f), 4.f, FLinearColor(0.f, 0.f, 0.f, 0.9f), 1.5f));
		Style.SetFillImage(FSlateRoundedBoxBrush(FLinearColor::White, 4.f));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(Fill);
	}
}
