// EmberRuins - 扉

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ruins/Core/ERTypes.h"
#include "ERDoor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USceneComponent;

/**
 * 滑らかに開く扉。必要な鍵を持ったプレイヤーが近づくと開く。
 * 必要な鍵を None にすると、近づいても開かない（レバーなどから Open を呼ぶ）。
 * アクターの原点が蝶番の位置になる。
 */
UCLASS()
class AERDoor : public AActor
{
	GENERATED_BODY()

public:
	AERDoor();

	/** 扉の ID（開閉状態の保存に使う。レベル内で重複させない） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	FName DoorId;

	/** 開くために必要な鍵（None ならレバーなど別の手段で開く） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	EERKeyType RequiredKey = EERKeyType::Stone;

	/** 開いた時の角度（度） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	float OpenYaw = 100.f;

	/** 開く速さ（大きいほど速い） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.1"))
	float OpenSpeed = 2.f;

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

	/** 扉を開く */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void Open();

	/** 扉が開き始めた時（見た目の演出用：カメラシェイク、埃、効果音など） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnOpenedBP();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	bool bOpen = false;
	float CurrentYaw = 0.f;

	/** 扉の両面の紋章。必要な鍵の色で光る（レバーで開く扉は緑） */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Emblems;
};
