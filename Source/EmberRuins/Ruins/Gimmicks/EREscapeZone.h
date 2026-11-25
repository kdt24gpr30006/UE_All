// EmberRuins - 脱出地点

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EREscapeZone.generated.h"

class UBoxComponent;

/**
 * 宝を持ったプレイヤーが到達するとクリアになる範囲。
 */
UCLASS()
class AEREscapeZone : public AActor
{
	GENERATED_BODY()

public:
	AEREscapeZone();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Zone;
};
