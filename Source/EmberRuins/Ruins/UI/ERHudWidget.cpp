// EmberRuins - HUD

#include "Ruins/UI/ERHudWidget.h"
#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Ruins/Player/ERInventoryComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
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

void UERHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!TimerText)
	{
		return;
	}

	const AERGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AERGameMode>() : nullptr;
	if (GameMode && GameMode->GetPhase() == EERGamePhase::Collapsing)
	{
		TimerText->SetText(FText::FromString(FString::Printf(TEXT("崩壊まで %.1f"), GameMode->GetCollapseRemaining())));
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
