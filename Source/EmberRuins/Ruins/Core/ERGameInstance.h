// EmberRuins - ゲームインスタンス（進行状況の保持）

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGameInstance.generated.h"

/**
 * レベルの再読み込みをまたいで進行状況（鍵、遺物、開けた扉など）を保持する。
 * セーブ/ロード（スロット EmberRuinsSlot）も担当する。
 */
UCLASS()
class UERGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	/** セーブスロット名 */
	static const FString SaveSlotName;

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

	/** 見つけた古代の金貨の ID */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TSet<FName> CollectedCoinIds;

	/** 今回の挑戦の合計時間（秒）。倒れて再開しても続きから数える */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	float RunTime = 0.f;

	/** 今回の挑戦で倒れた回数 */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	int32 Deaths = 0;

	/** 最後に触れた灯火の ID（なければ NAME_None） */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	FName LastSavePointId = NAME_None;

	/** 進行状況を初期化する（新規開始） */
	UFUNCTION(BlueprintCallable, Category = "Progress")
	void ResetProgress();

	/** 現在の進行状況とプレイヤーの状態を保存する。成功したら true */
	bool SaveProgress(const class AERPlayerCharacter* Player, FName SavePointId);

	/** セーブを読み込んで進行状況に反映する。無い、または壊れている場合は新規扱いにして false */
	bool LoadProgress();

	/** セーブを削除して新規扱いにする */
	void DeleteSave();

	/** 自己ベストを読み込む（無ければ初期値の記録を返す） */
	class UERRecordSave* LoadRecord() const;

	/** クリアの成績を自己ベストと比べて保存し、更新したかどうかを Result に書く */
	void SubmitRecord(struct FERRunResult& Result) const;

	/** 記録と設定を保存する */
	void SaveRecord(class UERRecordSave* Record) const;

	/** 途中から再開できるセーブを読み込んでいるか */
	bool HasCheckpoint() const { return !LastSavePointId.IsNone(); }

	/** 初回だけ出すヒントを、もう出したか */
	bool bHintAlertShown = false;
	bool bHintChaseShown = false;

	/** タイトル画面を一度表示したか（レベル再読み込みでは出さない） */
	bool bTitleShown = false;

	/** 読み込んだ位置と体力を、プレイヤーへ適用する分が残っているか */
	bool HasPendingRestore() const { return bPendingRestore; }

	/** 適用待ちの位置と体力を取り出す（取り出すと適用待ちは解除される） */
	bool ConsumePendingRestore(FTransform& OutTransform, float& OutHp);

private:
	FTransform SavedTransform;
	float SavedHp = 100.f;
	bool bPendingRestore = false;
};
