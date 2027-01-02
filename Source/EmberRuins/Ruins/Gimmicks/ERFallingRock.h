// EmberRuins - 落石（崩壊中、予告の影のあとに天井から落ちてくる）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERFallingRock.generated.h"

/** 床の位置に生成すると、予告 → 落下 → 砕ける、を 1 回行って消える。道は塞がない */
UCLASS()
class AERFallingRock : public AActor
{
	GENERATED_BODY()

public:
	AERFallingRock();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rock", meta = (ClampMin = "0"))
	float Damage = 15.f;

	/** 当たる半径 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rock", meta = (ClampMin = "10"))
	float HitRadius = 130.f;

	/** 影が出てから地面に当たるまでの秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rock", meta = (ClampMin = "0.3"))
	float WarnTime = 1.2f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Land();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> Rock;

	/** 床に出る赤い予告の円（守護者の攻撃と同じ見た目） */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UERTelegraphComponent> Marker;

	/** 着地の砂煙（この落石が消える時に、出すのをやめる） */
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> DustFx;

	float Elapsed = 0.f;
	float DropHeight = 800.f;
	bool bLanded = false;
};
