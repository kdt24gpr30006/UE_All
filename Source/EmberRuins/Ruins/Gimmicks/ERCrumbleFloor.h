// EmberRuins - 崩れる足場（乗ると震えて落ち、しばらくすると戻る）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERCrumbleFloor.generated.h"

UCLASS()
class AERCrumbleFloor : public AActor
{
	GENERATED_BODY()

public:
	AERCrumbleFloor();

	virtual void Tick(float DeltaSeconds) override;

	/** 乗ってから落ちるまでの秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crumble", meta = (ClampMin = "0.1"))
	float ShakeTime = 0.8f;

	/** 落ちてから元に戻るまでの秒数（戻らないと先へ進めなくなるため、必ず戻る） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crumble", meta = (ClampMin = "1"))
	float RespawnTime = 4.f;

private:
	enum class EPhase : uint8 { Ready, Shaking, Fallen };

	/** 当たり判定を持つ板（動かさない） */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> Slab;

	/** 見た目の板（震え、落下する） */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> Visual;

	EPhase Phase = EPhase::Ready;
	float Elapsed = 0.f;
};
