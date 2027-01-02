// EmberRuins - HUD

#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/AI/ERGuardianController.h"
#include "EngineUtils.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UERHudWidget::BindToPlayer(AERPlayerCharacter* Player)
{
	if (!Player || BoundPlayer == Player)
	{
		return;
	}

	BoundPlayer = Player;

	UERHealthComponent* Health = Player->GetHealth();
	UERInventoryComponent* Inventory = Player->GetInventory();

	Health->OnHealthChanged.AddUniqueDynamic(this, &UERHudWidget::HandleHealthChanged);
	Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UERHudWidget::HandleInventoryChanged);

	// 現在の状態で表示を初期化する
	HandleHealthChanged(Health->GetCurrentHp(), Health->MaxHp);
	HandleInventoryChanged();

	ShowMessage(FText::FromString(TEXT("遺跡の遺物を3つ集めて宝箱を開け、崩壊する前に入口から脱出せよ")), 7.f);
}

void UERHudWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (StaminaBar || !WidgetTree)
	{
		return;
	}

	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	if (TimerText)
	{
		TimerColor = TimerText->GetColorAndOpacity();
	}

	// 守護者の警戒（画面の中央より少し上）と、忍び足の表示
	AlertText = AddCenterText(Canvas, -330.f, 60);
	AlertBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("AlertBar"));
	UCanvasPanelSlot* AlertSlot = Canvas->AddChildToCanvas(AlertBar);
	AlertSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	AlertSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	AlertSlot->SetPosition(FVector2D(0.f, -280.f));
	AlertSlot->SetSize(FVector2D(160.f, 8.f));
	AlertBar->SetVisibility(ESlateVisibility::Hidden);
	SneakText = AddCenterText(Canvas, 230.f, 18);
	SneakText->SetText(FText::FromString(TEXT("忍び足")));
	SneakText->SetColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.8f, 1.f)));
	SneakText->SetVisibility(ESlateVisibility::Hidden);

	StaminaBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("StaminaBar"));
	StaminaBar->SetPercent(1.f);
	StaminaBar->SetFillColorAndOpacity(FLinearColor(0.55f, 0.85f, 0.3f));
	UCanvasPanelSlot* BarSlot = Canvas->AddChildToCanvas(StaminaBar);

	const UCanvasPanelSlot* HealthSlot = HealthBar ? Cast<UCanvasPanelSlot>(HealthBar->Slot) : nullptr;
	if (HealthSlot)
	{
		// 体力ゲージのすぐ下に、同じ幅で置く
		const FVector2D Pos = HealthSlot->GetPosition();
		const FVector2D Size = HealthSlot->GetSize();
		BarSlot->SetAnchors(HealthSlot->GetAnchors());
		BarSlot->SetAlignment(HealthSlot->GetAlignment());
		BarSlot->SetPosition(FVector2D(Pos.X, Pos.Y + Size.Y + 8.f));
		BarSlot->SetSize(FVector2D(Size.X, 12.f));
	}
	else
	{
		BarSlot->SetAnchors(FAnchors(0.5f, 1.f));
		BarSlot->SetAlignment(FVector2D(0.5f, 1.f));
		BarSlot->SetPosition(FVector2D(0.f, -50.f));
		BarSlot->SetSize(FVector2D(360.f, 12.f));
	}
}

void UERHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (StaminaBar && BoundPlayer)
	{
		StaminaBar->SetPercent(BoundPlayer->GetStaminaPercent());
		// 息切れ中は赤く、走っている間は明るく
		StaminaBar->SetFillColorAndOpacity(BoundPlayer->IsExhausted() ? FLinearColor(0.9f, 0.25f, 0.15f)
			: (BoundPlayer->IsSprinting() ? FLinearColor(0.8f, 1.f, 0.4f) : FLinearColor(0.55f, 0.85f, 0.3f)));
	}

	UpdateAlert();

	if (!TimerText)
	{
		return;
	}

	const AERGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AERGameMode>() : nullptr;
	if (GameMode && GameMode->GetPhase() == EERGamePhase::Collapsing)
	{
		TimerText->SetText(FText::FromString(FString::Printf(TEXT("崩壊まで %.1f"), GameMode->GetCollapseRemaining())));
		if (GameMode->GetCollapseRemaining() <= 30.f)
		{
			// 残り 30 秒: 赤く脈打たせて急かす
			const float Pulse = 0.5f + 0.5f * FMath::Cos(GameMode->GetCollapseRemaining() * 2.f * PI);
			TimerText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.1f + 0.35f * Pulse, 0.05f + 0.2f * Pulse)));
			TimerText->SetRenderScale(FVector2D(1.f + 0.12f * Pulse));
		}
	}
	else if (GameMode && GameMode->HasTreasure() == false)
	{
		// 目的を常に表示する（何をするゲームか分かるように）
		const int32 Relics = BoundPlayer ? BoundPlayer->GetInventory()->GetRelicCount() : 0;
		const bool bNoKeys = BoundPlayer && BoundPlayer->GetInventory()->GetOwnedKeys().Num() == 0;
		FString Objective = Relics < 3
			? FString::Printf(TEXT("目的: 遺物を集めて宝箱を開けよ（%d / 3）"), Relics)
			: FString(TEXT("目的: 奥の宝箱を開けよ"));
		if (bNoKeys && Relics == 0)
		{
			Objective += TEXT("\n扉を開ける鍵を探せ（光の柱が目印）");
		}
		TimerText->SetText(FText::FromString(Objective));
	}
}

UTextBlock* UERHudWidget::AddCenterText(UCanvasPanel* Canvas, float OffsetY, int32 Size)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetShadowOffset(FVector2D(2.f, 2.f));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	UCanvasPanelSlot* TextSlot = Canvas->AddChildToCanvas(Text);
	TextSlot->SetAutoSize(true);
	TextSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	TextSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	TextSlot->SetPosition(FVector2D(0.f, OffsetY));
	return Text;
}

void UERHudWidget::UpdateAlert()
{
	if (!AlertText || !AlertBar || !SneakText || !BoundPlayer)
	{
		return;
	}
	const bool bAlive = !BoundPlayer->GetHealth()->IsDead();
	SneakText->SetVisibility(bAlive && BoundPlayer->IsSneaking() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

	float Suspicion = 0.f;
	bool bChased = false;
	bool bSearching = false;
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		if (const AERGuardianController* Brain = Cast<AERGuardianController>(It->GetController()))
		{
			bChased |= Brain->GetState() == EERGuardianState::Chasing;
			bSearching |= Brain->GetState() == EERGuardianState::Searching;
			Suspicion = FMath::Max(Suspicion, Brain->GetSuspicion());
		}
	}

	const bool bShow = bAlive && (bChased || bSearching || Suspicion > 0.01f);
	AlertText->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	AlertBar->SetVisibility(bShow && !bChased && Suspicion > 0.01f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (bShow)
	{
		const FLinearColor Color = bChased ? FLinearColor(1.f, 0.12f, 0.05f) : FLinearColor(1.f, 0.75f, 0.1f);
		AlertText->SetText(FText::FromString(bChased ? TEXT("！") : TEXT("？")));
		AlertText->SetColorAndOpacity(FSlateColor(Color));
		AlertBar->SetPercent(Suspicion);
		AlertBar->SetFillColorAndOpacity(Color);
	}
}

void UERHudWidget::ShowMessage(const FText& Message, float Duration)
{
	if (!MessageText)
	{
		return;
	}

	MessageText->SetText(Message);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MessageTimer, this, &UERHudWidget::ClearMessage, Duration, false);
	}
}

void UERHudWidget::ClearMessage()
{
	if (MessageText)
	{
		MessageText->SetText(FText::GetEmpty());
	}
}

void UERHudWidget::HandleHealthChanged(float CurrentHp, float MaxHp)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(MaxHp > 0.f ? CurrentHp / MaxHp : 0.f);
	}

	OnHealthChangedBP(CurrentHp, MaxHp);
}

void UERHudWidget::HandleInventoryChanged()
{
	if (!BoundPlayer)
	{
		return;
	}

	const UERInventoryComponent* Inventory = BoundPlayer->GetInventory();

	if (RelicText)
	{
		RelicText->SetText(FText::FromString(FString::Printf(TEXT("遺物 %d / 3"), Inventory->GetRelicCount())));
	}

	if (KeysText)
	{
		FString KeyString;
		for (const EERKeyType Key : Inventory->GetOwnedKeys())
		{
			KeyString += ERKeyDisplayName(Key) + TEXT(" ");
		}
		KeysText->SetText(FText::FromString(KeyString.IsEmpty() ? TEXT("鍵: なし") : TEXT("鍵: ") + KeyString));
	}
}
