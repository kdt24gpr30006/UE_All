// EmberRuins - 小石（音で守護者をおびき寄せる。当てれば少し削れる）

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

	/** 守護者に当てた時に削る量。頭なら HeadMultiplier 倍 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pebble")
	float Damage = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pebble")
	float HeadMultiplier = 2.f;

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

	/** 投げた場所（当てられた守護者が向かう） */
	FVector ThrownFrom = FVector::ZeroVector;

	/** 音も攻撃も、最初に当たった 1 回だけ */
	bool bNoiseMade = false;
};
