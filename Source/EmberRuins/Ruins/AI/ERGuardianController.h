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

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	bool CanSee(const AERPlayerCharacter* Player) const;
	void SetState(EERGuardianState NewState);
	/** 経路で目標へ向かう。経路が取れない場合は、直線で向かう */
	void MoveTowards(const FVector& Goal, AActor* GoalActor = nullptr);
	void UpdatePatrol();
	void UpdateSearch(float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<AERGuardian> Guardian;

	EERGuardianState State = EERGuardianState::Patrolling;
	int32 PatrolIndex = 0;
	FVector LastKnownLocation = FVector::ZeroVector;
	float SearchElapsed = 0.f;
	/** 追跡中に見えなくなってからの経過時間（短い間は諦めずに追う） */
	float LostSightTime = 0.f;
};
