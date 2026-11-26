// EmberRuins - プレイヤーキャラクター

#pragma once

#include "CoreMinimal.h"
#include "EmberRuinsCharacter.h"
#include "ERPlayerCharacter.generated.h"

class UERHealthComponent;
class UERInventoryComponent;
class USoundBase;

/**
 * 探索者。移動、視点、ジャンプは親クラスから継承し、体力と所持品を持つ。
 */
UCLASS()
class AERPlayerCharacter : public AEmberRuinsCharacter
{
	GENERATED_BODY()

public:
	AERPlayerCharacter();

	UFUNCTION(BlueprintPure, Category = "Components")
	UERHealthComponent* GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Components")
	UERInventoryComponent* GetInventory() const { return Inventory; }

	/** 画面にメッセージを表示する（操作しているプレイヤーの HUD） */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowMessage(const FText& Message, float Duration = 2.5f);

	/** テスト用: 指定位置へ移動する（コンソールで ERTeleport X Y Z） */
	UFUNCTION(Exec)
	void ERTeleport(float X, float Y, float Z);

	/** テスト用: 体力を設定する（コンソールで ERSetHp 50） */
	UFUNCTION(Exec)
	void ERSetHp(float NewHp);

	/** テスト用: セーブを削除して新規扱いにする（コンソールで ERDeleteSave） */
	UFUNCTION(Exec)
	void ERDeleteSave();

	/** 死亡した時に呼ばれる（見た目の演出用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Events")
	void OnDiedBP();

	/** 水場から呼ばれる。Multiplier が 1 未満なら遅くし、1 で解除する */
	void SetWaterSlow(const AActor* Source, float Multiplier);

	/** 脱出演出: 操作を止め、Target へ歩きながら白い光に包まれて消える */
	void StartEscapeSequence(const FVector& Target, float Duration);

	bool IsInWater() const { return WaterSources.Num() > 0; }

	/** スタミナの割合 0..1（HUD 用） */
	UFUNCTION(BlueprintPure, Category = "Sprint")
	float GetStaminaPercent() const { return MaxStamina > 0.f ? Stamina / MaxStamina : 0.f; }

	/** 息切れ中（回復するまで走れない） */
	UFUNCTION(BlueprintPure, Category = "Sprint")
	bool IsExhausted() const { return bExhausted; }

	UFUNCTION(BlueprintPure, Category = "Sprint")
	bool IsSprinting() const { return bSprinting; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	float MaxStamina = 100.f;

	/** ダッシュ時の速度の倍率 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint", meta = (ClampMin = "1"))
	float SprintSpeedMultiplier = 1.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	float StaminaDrainPerSecond = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	float StaminaRegenPerSecond = 20.f;

	/** 走るのをやめてから回復が始まるまでの秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint")
	float StaminaRegenDelay = 0.8f;

	/** 息切れから復帰するスタミナの割合 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sprint", meta = (ClampMin = "0", ClampMax = "1"))
	float ExhaustedResumeRatio = 0.3f;

	/** 水中で体が沈んで見える深さ（見た目だけ） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float WaterSinkDepth = 30.f;

	/** 足音（地面）。BP のデフォルトで音を設定する */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps")
	TObjectPtr<USoundBase> FootstepSound;

	/** 足音（水場） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps")
	TObjectPtr<USoundBase> WaterFootstepSound;

	/** 歩いている時の足音の間隔（秒）。水中は 1.4 倍 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps", meta = (ClampMin = "0.1"))
	float FootstepInterval = 0.42f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	TMap<TWeakObjectPtr<const AActor>, float> WaterSources;
	float BaseWalkSpeed = 0.f;
	float FootstepTimer = 0.f;

	void UpdateMoveSpeed();
	void UpdateSprint(float DeltaSeconds);

	float Stamina = 100.f;
	bool bSprinting = false;
	bool bExhausted = false;
	float RegenWait = 0.f;
	float WaterMult = 1.f;
	float WaterSink = 0.f;
	float SprintBlend = 0.f;
	float BaseFOV = 0.f;
	FVector MeshBaseLocation = FVector::ZeroVector;
	FQuat MeshBaseRot = FQuat::Identity;

	bool bEscaping = false;
	FVector EscapeTarget = FVector::ZeroVector;
	float EscapeDuration = 1.f;
	float EscapeElapsed = 0.f;
	FVector MeshBaseScale = FVector::OneVector;

	UFUNCTION()
	void HandleDeath();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UERHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UERInventoryComponent> Inventory;
};
