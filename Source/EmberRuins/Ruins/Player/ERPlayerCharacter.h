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

	/** 忍び足を切り替える（C キーと同じ。コンソールからも ERSneak で使える） */
	UFUNCTION(Exec)
	void ERSneak();

	/** 小石を構えて狙う（Q / 右クリックを押した時と同じ） */
	UFUNCTION(Exec)
	void ERAim();

	/** 狙った所へ小石を投げる（Q / 右クリックを離した時と同じ） */
	UFUNCTION(Exec)
	void ERThrow();

	/** 投げずに構えをやめる */
	void CancelAim();

	UFUNCTION(BlueprintPure, Category = "Pebble")
	bool IsAiming() const { return bAiming; }

	/** 狙っている所に落とせば、音に気づく守護者がいるか */
	bool IsAimHeard() const { return bAimHeard; }

	/** 小石が最初に当たる見込みの場所 */
	/** 今の狙いで投げると、守護者の体に当たるか */
	UFUNCTION(BlueprintPure, Category = "Pebble")
	bool IsAimOnGuardian() const { return bAimOnGuardian; }

	UFUNCTION(BlueprintPure, Category = "Pebble")
	FVector GetAimLanding() const { return AimLanding; }

	/** 小石を投げられる状態か */
	bool IsPebbleReady() const;

	/** 次の小石を投げられるまでの秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pebble", meta = (ClampMin = "0"))
	float PebbleCooldown = 1.2f;

	/** 小石を投げる速さ */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pebble")
	float PebbleSpeed = 1300.f;

	/** 死亡した時に呼ばれる（見た目の演出用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Events")
	void OnDiedBP();

	/** 水場から呼ばれる。Multiplier が 1 未満なら遅くし、1 で解除する */
	void SetWaterSlow(const AActor* Source, float Multiplier);

	/** 脱出演出: 操作を止め、Target へ歩きながら白い光に包まれて消える */
	void StartEscapeSequence(const FVector& Target, float Duration);

	bool IsInWater() const { return WaterSources.Num() > 0; }

	/**
	 * 攻撃を受ける（守護者、槍、落石）。画面と音で反応し、From から遠ざかる向きへ弾かれる。
	 * 直後の無敵時間や脱出演出の間は受けず、false を返す。
	 */
	bool TryTakeHit(float Damage, AActor* Source, const FVector& From);

	/** 忍び足（遅いが足音がせず、見つかりにくい） */
	UFUNCTION(BlueprintPure, Category = "Sneak")
	bool IsSneaking() const { return bSneaking; }

	/** 足音が守護者に届く距離。止まっている時と忍び足では 0 */
	float GetNoiseRadius() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sneak", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SneakSpeedMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sneak")
	float WalkNoiseRadius = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sneak")
	float SprintNoiseRadius = 1100.f;

	/** 攻撃を受けた後の無敵時間（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit", meta = (ClampMin = "0"))
	float HitInvulnerableTime = 1.5f;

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

	/** 足音（地面）。足が着いた瞬間に、この中からランダムに 1 つ鳴らす。空なら /Game/EmberRuins/Audio の SW_FootStep_0〜 を読む */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	/** 足音（水場）。空なら SW_WaterStep_0〜 を読む */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps")
	TArray<TObjectPtr<USoundBase>> WaterFootstepSounds;

	/** ダッシュ中の足音の音量倍率 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps", meta = (ClampMin = "0.1"))
	float SprintFootstepVolume = 1.2f;

	/** 足のボーンが見つからない時だけ使う、足音の間隔（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Footsteps", meta = (ClampMin = "0.1"))
	float FootstepInterval = 0.42f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	TMap<TWeakObjectPtr<const AActor>, float> WaterSources;
	float BaseWalkSpeed = 0.f;
	float FootstepTimer = 0.f;

	/** 足が地面に着いた瞬間を、アニメのボーンの高さから検出する（0=左, 1=右） */
	void UpdateFootsteps(float DeltaSeconds, bool bWalking);
	void PlayFootstep();
	FName FootBones[2] = { TEXT("foot_l"), TEXT("foot_r") };
	float FootMin[2] = { 0.f, 0.f };
	float FootMax[2] = { 0.f, 0.f };
	bool bFootRangeReset = true;
	double LastAnyStepTime = 0.0;
	bool bFootDown[2] = { true, true };
	double LastStepTime[2] = { 0.0, 0.0 };
	bool bFootBonesValid = false;
	int32 LastFootstepIndex = -1;


	void UpdateMoveSpeed();
	void UpdateSprint(float DeltaSeconds);
	void UpdateSneak();

	/** 被弾と瀕死を、画面の赤みと心音で伝える */
	void UpdateHurtEffects(float DeltaSeconds);

	UFUNCTION()
	void HandleHealthChanged(float CurrentHp, float MaxHp);

	bool bSneaking = false;
	double PebbleReadyTime = 0.0;

	/** 構えている間の、軌道の表示とカメラの寄り */
	void UpdateAim(float DeltaSeconds);

	/** 照準（画面の中央）の先へ届く投げ方を求める */
	FVector SolveThrow(FVector& OutStart) const;

	bool bAiming = false;
	/** キーで構えたか（離した時に投げる） */
	bool bAimByKey = false;
	bool bAimHeard = false;
	bool bAimOnGuardian = false;
	FVector AimLanding = FVector::ZeroVector;
	FVector AimStart = FVector::ZeroVector;
	FVector AimVelocity = FVector::ZeroVector;
	float AimBlend = 0.f;
	float BaseArmLength = 0.f;
	FVector BaseSocketOffset = FVector::ZeroVector;

	/** 軌道を示す点と、落ちる場所の円 */
	UPROPERTY()
	TArray<TObjectPtr<class UStaticMeshComponent>> AimDots;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UERTelegraphComponent> AimMarker;

	/** 腰の小さな灯り。暗い所でも、足元と自分の姿が見えるようにする */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<class UPointLightComponent> Lantern;

	double HitInvulnerableUntil = 0.0;
	float LastHp = -1.f;
	/** 画面の赤み 0..1（時間で薄れる） */
	float HurtFlash = 0.f;
	float HeartbeatWait = 0.f;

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
