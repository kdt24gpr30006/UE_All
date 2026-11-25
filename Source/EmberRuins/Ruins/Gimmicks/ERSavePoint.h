// EmberRuins - 灯火（触れると進行状況を保存する）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERSavePoint.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UPointLightComponent;

/**
 * 触れると保存し、炎が灯る。崩壊中は保存できない。
 * 炎の見た目（Niagara）は、継承した BP で LightFX に割り当てる。
 */
UCLASS()
class AERSavePoint : public AActor
{
	GENERATED_BODY()

public:
	AERSavePoint();

	/** 灯火の ID（レベル内で重複させない） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SavePoint")
	FName SavePointId;

	/** 灯った時（見た目や効果音の追加用）。bInitial は、読み込み時にすでに灯っていた場合 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SavePoint")
	void OnLit(bool bInitial);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SetLit(bool bInitial);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Pedestal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraComponent> LightFX;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Light;
};
