// EmberRuins - ポーズ画面

#include "Ruins/UI/ERPauseWidget.h"
#include "Ruins/UI/ERUiStyle.h"
#include "Ruins/Core/ERPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// 視点の速さは 0.2〜2 倍。スライダーの 0..1 と相互に変換する
	constexpr float MinSensitivity = 0.2f;
	constexpr float MaxSensitivity = 2.f;

	UTextBlock* MakePauseText(UWidgetTree* Tree, const TCHAR* String, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(String));
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetJustification(ETextJustify::Center);
		return Text;
	}

	void AddPauseRow(UVerticalBox* Column, UWidget* Child, float TopPadding)
	{
		UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Child);
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetPadding(FMargin(0.f, TopPadding, 0.f, 0.f));
	}
}

USlider* UERPauseWidget::AddSlider(UVerticalBox* Column, const TCHAR* Name, float Value)
{
	AddPauseRow(Column, MakePauseText(WidgetTree, Name, 16, FLinearColor(0.85f, 0.8f, 0.7f)), 14.f);
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Box->SetWidthOverride(320.f);
	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetValue(Value);
	Slider->OnValueChanged.AddDynamic(this, &UERPauseWidget::HandleSettingChanged);
	Box->AddChild(Slider);
	AddPauseRow(Column, Box, 4.f);
	return Slider;
}

UButton* UERPauseWidget::AddButton(UVerticalBox* Column, const TCHAR* Text)
{
	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Box->SetWidthOverride(320.f);
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->AddChild(MakePauseText(WidgetTree, Text, 20, FLinearColor::Black));
	ERUi::StyleButton(Button);
	Box->AddChild(Button);
	AddPauseRow(Column, Box, 10.f);
	return Button;
}

TSharedRef<SWidget> UERPauseWidget::RebuildWidget()
{
	SetIsFocusable(true);
	const AERPlayerController* PC = Cast<AERPlayerController>(GetOwningPlayer());
	if (WidgetTree && !WidgetTree->RootWidget && PC)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;

		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Backdrop->SetBrushColor(FLinearColor(0.02f, 0.015f, 0.01f, 0.85f));
		Backdrop->SetHorizontalAlignment(HAlign_Center);
		Backdrop->SetVerticalAlignment(VAlign_Center);
		UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop);
		BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BackdropSlot->SetOffsets(FMargin(0.f));

		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Backdrop->SetContent(Column);
		AddPauseRow(Column, MakePauseText(WidgetTree, TEXT("ポーズ"), 40, FLinearColor(1.f, 0.62f, 0.2f)), 0.f);
		AddButton(Column, TEXT("再開する"))->OnClicked.AddDynamic(this, &UERPauseWidget::HandleResume);
		AddButton(Column, TEXT("最後の灯火からやり直す"))->OnClicked.AddDynamic(this, &UERPauseWidget::HandleRetry);
		AddButton(Column, TEXT("タイトルへ"))->OnClicked.AddDynamic(this, &UERPauseWidget::HandleTitle);

		SensitivitySlider = AddSlider(Column, TEXT("視点の速さ"), (PC->GetLookSensitivity() - MinSensitivity) / (MaxSensitivity - MinSensitivity));
		VolumeSlider = AddSlider(Column, TEXT("音量"), PC->GetVolume());
		ShakeSlider = AddSlider(Column, TEXT("画面の揺れ"), PC->GetShakeScale());

		AddPauseRow(Column, MakePauseText(WidgetTree,
			TEXT("WASD: 移動　Space: ジャンプ　Shift: 走る　C: 忍び足　Q（長押し）: 小石を狙って投げる　P: 再開"), 15, FLinearColor(0.7f, 0.7f, 0.7f)), 24.f);
	}
	return Super::RebuildWidget();
}

FReply UERPauseWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::P || Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right))
	{
		HandleResume();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UERPauseWidget::HandleResume()
{
	if (AERPlayerController* PC = Cast<AERPlayerController>(GetOwningPlayer()))
	{
		PC->ClosePause();
	}
}

void UERPauseWidget::HandleRetry()
{
	if (AERPlayerController* PC = Cast<AERPlayerController>(GetOwningPlayer()))
	{
		PC->RestartFromPause(false);
	}
}

void UERPauseWidget::HandleTitle()
{
	if (AERPlayerController* PC = Cast<AERPlayerController>(GetOwningPlayer()))
	{
		PC->RestartFromPause(true);
	}
}

void UERPauseWidget::HandleSettingChanged(float Value)
{
	AERPlayerController* PC = Cast<AERPlayerController>(GetOwningPlayer());
	if (PC && SensitivitySlider && VolumeSlider && ShakeSlider)
	{
		PC->SetSettings(FMath::Lerp(MinSensitivity, MaxSensitivity, SensitivitySlider->GetValue()), VolumeSlider->GetValue(), ShakeSlider->GetValue());
	}
}
