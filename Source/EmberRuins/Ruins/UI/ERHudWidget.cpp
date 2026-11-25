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
		TimerText->SetText(FText::GetEmpty());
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
