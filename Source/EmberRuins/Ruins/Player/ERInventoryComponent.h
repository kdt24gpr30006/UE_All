// EmberRuins - 所持品コンポーネント（鍵と遺物）

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Ruins/Core/ERTypes.h"
#include "ERInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEROnInventoryChanged);

/**
 * 鍵と遺物の所持を扱う。実際のデータは UERGameInstance が保持し、
 * このコンポーネントはその窓口として通知を出す。
 */
UCLASS(ClassGroup = (EmberRuins), meta = (BlueprintSpawnableComponent))
class UERInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UERInventoryComponent();

	/** 所持品が変化した時 */
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FEROnInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddKey(EERKeyType Key);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasKey(EERKeyType Key) const;

	/** 遺物を取得する。すでに取得済みの ID なら何もせず false を返す */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddRelic(FName RelicId);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetRelicCount() const;

	/** 所持している鍵の一覧 */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<EERKeyType> GetOwnedKeys() const;

	/** 画面更新などのために、現在の状態で通知を出す */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void BroadcastChanged();

private:
	class UERGameInstance* GetProgress() const;
};
