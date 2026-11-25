// EmberRuins - レバー（触れると、つながった扉を開く）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERLever.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class AERDoor;

UCLASS()
class AERLever : public AActor
{
	GENERATED_BODY()

public:
	AERLever();

	/** レバーの ID（作動状態の保存に使う。レベル内で重複させない） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lever")
	FName LeverId;

	/** 作動すると開く扉 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lever")
	TArray<TObjectPtr<AERDoor>> Doors;

	UFUNCTION(BlueprintPure, Category = "Lever")
	bool IsActivated() const { return bActivated; }

	/** 作動した時（見た目の演出用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Lever")
	void OnActivatedBP();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void Activate(bool bSilent);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Handle;

	bool bActivated = false;
};
