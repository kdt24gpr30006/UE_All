// EmberRuins - HUD

#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/UI/ERUiStyle.h"
#include "Components/Border.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERSfx.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/AI/ERGuardianController.h"
#include "Ruins/Gimmicks/ERLever.h"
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

	// 目的とメッセージは、画面の中央にそろえる
	auto Center = [](UTextBlock* Text, float AnchorY, float OffsetY)
	{
		if (UCanvasPanelSlot* TextSlot = Text ? Cast<UCanvasPanelSlot>(Text->Slot) : nullptr)
		{
			TextSlot->SetAutoSize(true);
			TextSlot->SetAnchors(FAnchors(0.5f, AnchorY));
			TextSlot->SetAlignment(FVector2D(0.5f, AnchorY));
			TextSlot->SetPosition(FVector2D(0.f, OffsetY));
			Text->SetJustification(ETextJustify::Center);
			Text->SetShadowOffset(FVector2D(1.5f, 1.5f));
			Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		}
	};
	Center(TimerText, 0.f, 28.f);
	Center(MessageText, 1.f, -120.f);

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
	AttackText = AddCenterText(Canvas, -245.f, 26);
	AttackText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.35f, 0.15f)));
	AttackText->SetVisibility(ESlateVisibility::Hidden);
	AimText = AddCenterText(Canvas, 0.f, 26);
	AimText->SetText(FText::FromString(TEXT("＋")));
	AimText->SetVisibility(ESlateVisibility::Hidden);
	AimHelpText = AddCenterText(Canvas, 180.f, 18);
	AimHelpText->SetVisibility(ESlateVisibility::Hidden);

	// 左上の体力と持ち物を、暗い板の上にまとめる
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.015f, 0.01f, 0.55f), 8.f, FLinearColor(1.f, 0.5f, 0.12f, 0.25f), 1.f));
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel);
	PanelSlot->SetZOrder(-10);
	PanelSlot->SetPosition(FVector2D(24.f, 24.f));
	PanelSlot->SetSize(FVector2D(424.f, 236.f));
	ERUi::StyleBar(HealthBar, FLinearColor(0.85f, 0.16f, 0.1f));
	ERUi::StyleBar(AlertBar, FLinearColor(1.f, 0.75f, 0.1f));

	StaminaBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("StaminaBar"));
	StaminaBar->SetPercent(1.f);
	ERUi::StyleBar(StaminaBar, FLinearColor(0.55f, 0.85f, 0.3f));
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
	UpdateItems();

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
		// 目的を常に表示する（次に何をするか分かるように）
		TimerText->SetText(FText::FromString(GetObjective()));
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

FString UERHudWidget::GetObjective() const
{
	if (!BoundPlayer)
	{
		return FString();
	}
	const UERInventoryComponent* Inventory = BoundPlayer->GetInventory();
	const int32 Relics = Inventory->GetRelicCount();
	FString Next;
	if (!Inventory->HasKey(EERKeyType::Stone))
	{
		Next = TEXT("光の柱の下で、石の鍵を手に入れよ");
	}
	else if (!Inventory->HasKey(EERKeyType::Bronze))
	{
		bool bLeverDone = true;
		for (TActorIterator<AERLever> It(GetWorld()); It; ++It)
		{
			bLeverDone &= It->IsActivated();
		}
		Next = bLeverDone ? TEXT("水路の北の小部屋で、青銅の鍵を手に入れよ") : TEXT("青い紋章の扉の先、水路でレバーを探せ");
	}
	else if (!Inventory->HasKey(EERKeyType::Gold))
	{
		Next = TEXT("赤銅の紋章の扉の先で、黄金の鍵を手に入れよ");
	}
	else
	{
		Next = Relics < 3 ? TEXT("残りの遺物を探せ（青白い水晶）") : TEXT("金の紋章の扉の先で、宝を手に入れよ");
	}
	return Next;
}

void UERHudWidget::UpdateItems()
{
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	const AERGameMode* GameMode = GetWorld()->GetAuthGameMode<AERGameMode>();
	if (!KeysText || !BoundPlayer || !Progress || !GameMode)
	{
		return;
	}
	FString Keys;
	for (const EERKeyType Key : BoundPlayer->GetInventory()->GetOwnedKeys())
	{
		Keys += ERKeyDisplayName(Key) + TEXT(" ");
	}
	const FString Items = FString::Printf(TEXT("鍵: %s\n金貨: %d / %d\n小石 [Q 長押し]: %s"), Keys.IsEmpty() ? TEXT("なし") : *Keys,
		Progress->CollectedCoinIds.Num(), GameMode->GetTotalCoins(), BoundPlayer->IsPebbleReady() ? TEXT("投げられる") : TEXT("拾っている…"));
	if (Items != ItemsShown)
	{
		ItemsShown = Items;
		KeysText->SetText(FText::FromString(Items));
	}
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
	const AERGuardian* Attacker = nullptr;
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		if (const AERGuardianController* Brain = Cast<AERGuardianController>(It->GetController()))
		{
			bChased |= Brain->GetState() == EERGuardianState::Chasing;
			bSearching |= Brain->GetState() == EERGuardianState::Searching;
			Suspicion = FMath::Max(Suspicion, Brain->GetSuspicion());
			if (It->IsAttacking() && (!Attacker || It->GetAttackProgress() > Attacker->GetAttackProgress()))
			{
				Attacker = *It;
			}
		}
	}

	// 初めて警戒された時と、初めて追われた時だけ、対処の仕方を教える
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (bAlive && bChased && !Progress->bHintChaseShown)
		{
			Progress->bHintChaseShown = true;
			ShowMessage(FText::FromString(TEXT("見つかった！ 床の赤い範囲から出て避け、Shift で逃げろ")), 5.f);
		}
		else if (bAlive && !bChased && (bSearching || Suspicion > 0.2f) && !Progress->bHintAlertShown)
		{
			Progress->bHintAlertShown = true;
			ShowMessage(FText::FromString(TEXT("守護者が警戒している。C で忍び足、Q 長押しで小石を狙って投げ、気をそらせる")), 6.f);
		}
	}

	// 攻撃の名前と、当たるまでのゲージ（床の範囲が見えない時にも分かるように）
	const bool bAttack = bAlive && Attacker;
	AttackText->SetVisibility(bAttack ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (bAttack)
	{
		const EERGuardianAttack Kind = Attacker->GetAttack();
		AttackText->SetText(FText::FromString(Kind == EERGuardianAttack::Sweep ? TEXT("なぎ払い") : (Kind == EERGuardianAttack::Slam ? TEXT("叩きつけ") : TEXT("突進"))));
	}

	// 小石の照準。音に気づく守護者がいれば橙にする
	const bool bAim = bAlive && BoundPlayer->IsAiming();
	AimText->SetVisibility(bAim ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	AimHelpText->SetVisibility(AimText->GetVisibility());
	if (bAim)
	{
		const FSlateColor AimColor(BoundPlayer->IsAimHeard() ? FLinearColor(1.f, 0.55f, 0.1f) : FLinearColor(0.7f, 0.9f, 1.f));
		AimText->SetColorAndOpacity(AimColor);
		AimHelpText->SetColorAndOpacity(AimColor);
		AimHelpText->SetText(FText::FromString(BoundPlayer->IsAimHeard() ? TEXT("守護者に音が届く　離す: 投げる　Shift: やめる") : TEXT("離す: 投げる　Shift: やめる")));
	}

	const bool bShow = bAlive && (bChased || bSearching || Suspicion > 0.01f);
	AlertText->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	AlertBar->SetVisibility(bShow && (bAttack || (!bChased && Suspicion > 0.01f)) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (bShow)
	{
		const FLinearColor Color = bChased ? FLinearColor(1.f, 0.12f, 0.05f) : FLinearColor(1.f, 0.75f, 0.1f);
		AlertText->SetText(FText::FromString(bChased ? TEXT("！") : TEXT("？")));
		AlertText->SetColorAndOpacity(FSlateColor(Color));
		AlertBar->SetPercent(bAttack ? Attacker->GetAttackProgress() : Suspicion);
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
}
