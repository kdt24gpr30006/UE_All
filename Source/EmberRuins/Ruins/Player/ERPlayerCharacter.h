// EmberRuins - プレイヤーキャラクター

#pragma once

#include "CoreMinimal.h"
#include "EmberRuinsCharacter.h"
#include "ERPlayerCharacter.generated.h"

class UERHealthComponent;
class UERInventoryComponent;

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

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleDeath();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UERHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UERInventoryComponent> Inventory;
};
