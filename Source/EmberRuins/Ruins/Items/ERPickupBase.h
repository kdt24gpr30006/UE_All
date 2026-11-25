// EmberRuins - 取得物の基底クラス

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERPickupBase.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class AERPlayerCharacter;
class UERGameInstance;

/**
 * プレイヤーが触れると効果を出し、消える取得物の基底。
 * 派生クラスは TryCollect で効果を実装する。二重取得は防がれる。
 */
UCLASS()
class AERPickupBase : public AActor
{
	GENERATED_BODY()

public:
	AERPickupBase();

	/** 取得物の ID（セーブ時の識別に使う。レベル内で重複させない） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	FName PickupId;

	/** 取得された時（見た目の演出用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pickup")
	void OnPickedUpBP(AERPlayerCharacter* Player);

protected:
	virtual void BeginPlay() override;

	/** 効果を適用する。成功したら true（false なら取得されず残る） */
	virtual bool TryCollect(AERPlayerCharacter* Player) { return false; }

	/** 既に取得済みなら true（再読み込み後に配置を消すために使う） */
	virtual bool IsAlreadyCollected(const UERGameInstance* Progress) const { return false; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bCollected = false;
};
