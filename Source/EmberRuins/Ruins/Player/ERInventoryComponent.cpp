// EmberRuins - 所持品コンポーネント

#include "Ruins/Player/ERInventoryComponent.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Engine/World.h"

UERInventoryComponent::UERInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UERGameInstance* UERInventoryComponent::GetProgress() const
{
	const UWorld* World = GetWorld();
	return World ? Cast<UERGameInstance>(World->GetGameInstance()) : nullptr;
}

void UERInventoryComponent::AddKey(EERKeyType Key)
{
	if (UERGameInstance* Progress = GetProgress())
	{
		if (Key != EERKeyType::None)
		{
			Progress->OwnedKeys.Add(Key);
			OnInventoryChanged.Broadcast();
		}
	}
}

bool UERInventoryComponent::HasKey(EERKeyType Key) const
{
	const UERGameInstance* Progress = GetProgress();
	return Progress && Progress->OwnedKeys.Contains(Key);
}

bool UERInventoryComponent::AddRelic(FName RelicId)
{
	UERGameInstance* Progress = GetProgress();
	if (!Progress || RelicId.IsNone() || Progress->CollectedRelicIds.Contains(RelicId))
	{
		return false;
	}

	Progress->CollectedRelicIds.Add(RelicId);
	OnInventoryChanged.Broadcast();
	return true;
}

int32 UERInventoryComponent::GetRelicCount() const
{
	const UERGameInstance* Progress = GetProgress();
	return Progress ? Progress->CollectedRelicIds.Num() : 0;
}

TArray<EERKeyType> UERInventoryComponent::GetOwnedKeys() const
{
	const UERGameInstance* Progress = GetProgress();
	return Progress ? Progress->OwnedKeys.Array() : TArray<EERKeyType>();
}

void UERInventoryComponent::BroadcastChanged()
{
	OnInventoryChanged.Broadcast();
}
