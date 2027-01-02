// EmberRuins - 自己ベストの記録（進行状況のセーブとは別に、クリアしても消えない）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ERRecordSave.generated.h"

/** スロット名 EmberRuinsRecord */
UCLASS()
class UERRecordSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 ClearCount = 0;

	/** 最短クリアタイム（秒） */
	UPROPERTY()
	float BestTime = 0.f;

	/** 最高得点（0〜100）。ランクはここから求める */
	UPROPERTY()
	int32 BestScore = 0;

	/** 視点の速さの倍率 */
	UPROPERTY()
	float LookSensitivity = 1.f;

	/** 全体の音量 0..1 */
	UPROPERTY()
	float Volume = 1.f;

	/** 画面の揺れの強さ 0..1（酔いやすい人は 0 にできる） */
	UPROPERTY()
	float ShakeScale = 1.f;
};
