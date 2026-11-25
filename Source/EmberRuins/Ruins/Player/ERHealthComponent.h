// EmberRuins - 体力コンポーネント

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ERHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEROnHealthChanged, float, CurrentHp, float, MaxHp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEROnDeath);

/**
 * 体力を管理する。オーナーが受けたダメージ（AnyDamage）で減少し、0 以下で死亡する。
 * 死亡通知は 1 回のみ発行される。
 */
UCLASS(ClassGroup = (EmberRuins), meta = (BlueprintSpawnableComponent))
class UERHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UERHealthComponent();

	/** 最大体力 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "1"))
	float MaxHp = 100.f;

	/** 体力が変化した時 */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FEROnHealthChanged OnHealthChanged;

	/** 死亡した時（1 回のみ） */
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FEROnDeath OnDeath;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHp() const { return CurrentHp; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHp() const { return MaxHp; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHpRatio() const { return MaxHp > 0.f ? CurrentHp / MaxHp : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bIsDead; }

	/** 回復する（死亡中は無効） */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Heal(float Amount);

	/** 全回復する（死亡中は無効） */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void HealFull();

	/** 体力を直接設定する（ロード用）。死亡通知は出さない */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetCurrentHp(float NewHp);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const class UDamageType* DamageType,
		class AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float CurrentHp = 100.f;

	bool bIsDead = false;
};
