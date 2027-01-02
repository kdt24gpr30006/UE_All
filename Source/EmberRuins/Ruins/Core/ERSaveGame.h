// EmberRuins - セーブデータ

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Ruins/Core/ERTypes.h"
#include "ERSaveGame.generated.h"

/** 灯火に触れた時点の進行状況（スロット名 EmberRuinsSlot） */
UCLASS()
class UERSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** セーブデータの版。互換性のない変更をした時に上げる */
	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	FTransform PlayerTransform;

	UPROPERTY()
	float CurrentHp = 100.f;

	UPROPERTY()
	float MaxHp = 100.f;

	UPROPERTY()
	TSet<EERKeyType> OwnedKeys;

	UPROPERTY()
	TSet<FName> CollectedRelicIds;

	UPROPERTY()
	TSet<FName> UsedPickupIds;

	UPROPERTY()
	TSet<FName> OpenedDoorIds;

	UPROPERTY()
	TSet<FName> CollectedCoinIds;

	UPROPERTY()
	float RunTime = 0.f;

	UPROPERTY()
	int32 Deaths = 0;

	UPROPERTY()
	FName LastSavePointId = NAME_None;
};
