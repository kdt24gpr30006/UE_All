// EmberRuins - ゲームインスタンス（進行状況の保持）

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGameInstance.generated.h"

/**
 * レベルの再読み込みをまたいで進行状況（鍵、遺物、開けた扉など）を保持する。
 * セーブ/ロードは M3 で追加する。
 */
UCLASS()
class UERGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** 所持している鍵 */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TSet<EERKeyType> OwnedKeys;

	/** 取得済みの遺物 ID */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TSet<FName> CollectedRelicIds;

	/** 消費済みの取得物 ID（壺など） */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TSet<FName> UsedPickupIds;

	/** 開けた扉の ID */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TSet<FName> OpenedDoorIds;

	/** 最後に触れた灯火の ID（なければ NAME_None） */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	FName LastSavePointId = NAME_None;

	/** 進行状況を初期化する（新規開始） */
	UFUNCTION(BlueprintCallable, Category = "Progress")
	void ResetProgress();
};
