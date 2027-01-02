// EmberRuins - 守護者の頭脳（巡回 → 追跡 → 探索 → 巡回）

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Ruins/Core/ERTypes.h"
#include "ERGuardianController.generated.h"

class AERGuardian;
class AERPlayerCharacter;

UCLASS()
class AERGuardianController : public AAIController
{
	GENERATED_BODY()

public:
	AERGuardianController();

	UFUNCTION(BlueprintPure, Category = "Guardian")
	EERGuardianState GetState() const { return State; }

	/** 警戒の度合い 0..1。1 になると追跡を始める */
	UFUNCTION(BlueprintPure, Category = "Guardian")
	float GetSuspicion() const { return Suspicion; }

	/** 物音がした。Radius 以内で、追跡中でなければ、調べに行く */
	void HearNoise(const FVector& Location, float Radius);

	/** 小石を当てられた: 投げられた場所へ向かう（追跡中は、その場所を覚える） */
	void HitFrom(const FVector& Location);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	bool CanSee(const AERPlayerCharacter* Player) const;
	void SetState(EERGuardianState NewState);
	/**
	 * Goal の方へ直接進む。岩や柱があれば、左右に避けて回り込む。
	 * レベルにナビメッシュが無いので MoveTo は使わない（失敗するたびに速度が 0 に戻り、FPS で速さが変わってしまう）。
	 */
	void SteerTowards(const FVector& Goal, float StopDistance);

	void UpdatePatrol();
	void UpdateSearch(float DeltaSeconds);

	/** 見えている間は警戒を溜め、見えなければ下げる。1 になったら true */
	bool UpdateSuspicion(const AERPlayerCharacter* Player, bool bSees, float DeltaSeconds);

	/** 足音が聞こえたか（壁越しでは半分の距離まで） */
	bool CanHear(const AERPlayerCharacter* Player) const;

	/** 足音のした方へ調べに行く */
	void Investigate(const FVector& Location);

	UPROPERTY()
	TObjectPtr<AERGuardian> Guardian;

	EERGuardianState State = EERGuardianState::Patrolling;
	int32 PatrolIndex = 0;
	FVector LastKnownLocation = FVector::ZeroVector;
	float SearchElapsed = 0.f;
	/** 探す場所へ向かっている時間（着けない場合に諦めるため） */
	float SearchTravel = 0.f;
	float Suspicion = 0.f;
	/** 障害物を避ける側（1 か -1）と、その側を保つ残り時間（左右に迷って止まるのを防ぐ） */
	float SteerSide = 1.f;
	float SteerHold = 0.f;
	/** 進もうとしているのに、ほとんど動けていない時間 */
	float StuckTime = 0.f;
	/** 追跡中に見えなくなってからの経過時間（短い間は諦めずに追う） */
	float LostSightTime = 0.f;
};
