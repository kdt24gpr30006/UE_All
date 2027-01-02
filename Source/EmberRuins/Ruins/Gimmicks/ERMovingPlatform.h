// EmberRuins - 動く足場（2 点の間を往復する）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERMovingPlatform.generated.h"

UCLASS()
class AERMovingPlatform : public AActor
{
	GENERATED_BODY()

public:
	AERMovingPlatform();

	virtual void Tick(float DeltaSeconds) override;

	/** 置いた位置から、もう一方の端までのずれ（ワールド座標の向き） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Platform")
	FVector Travel = FVector(500.f, 0.f, 0.f);

	/** 片道の移動にかかる秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Platform", meta = (ClampMin = "0.5"))
	float MoveTime = 3.f;

	/** 端で止まる秒数（飛び乗るための間） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Platform", meta = (ClampMin = "0"))
	float WaitTime = 1.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> Slab;

	FVector Start = FVector::ZeroVector;
	float Elapsed = 0.f;
};
