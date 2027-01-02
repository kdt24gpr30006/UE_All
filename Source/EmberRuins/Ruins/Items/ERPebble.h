// EmberRuins - 小石（投げて音を立て、守護者をおびき寄せる）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERPebble.generated.h"

UCLASS()
class AERPebble : public AActor
{
	GENERATED_BODY()

public:
	AERPebble();

	/** 落ちた音が守護者に届く距離 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pebble")
	float NoiseRadius = 1300.f;

	/** この向きと速さで投げる */
	void Throw(const FVector& Velocity);

private:
	UFUNCTION()
	void HandleBounce(const FHitResult& Hit, const FVector& ImpactVelocity);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UProjectileMovementComponent> Movement;

	/** 音で呼び寄せるのは、最初に当たった 1 回だけ */
	bool bNoiseMade = false;
};
