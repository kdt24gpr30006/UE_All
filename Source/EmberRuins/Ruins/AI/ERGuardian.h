// EmberRuins - 守護者（巡回し、プレイヤーを見つけたら追う）

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Ruins/Core/ERTypes.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UWidgetComponent;
class UCapsuleComponent;

#include "ERGuardian.generated.h"

/**
 * 遺跡を巡回する守護者。見た目は継承した BP でメッシュを設定する。
 * 行動の判断は AERGuardianController が行う。
 */
/** 守護者の攻撃。どれも床に範囲が出て、たまりきった瞬間に当たる */
UENUM(BlueprintType)
enum class EERGuardianAttack : uint8
{
	None,
	/** なぎ払い: 前方の扇 */
	Sweep,
	/** 叩きつけ: 自分の周りの円 */
	Slam,
	/** 突進: 前方の帯。離れた相手に使う */
	Charge,
};

UCLASS()
class AERGuardian : public ACharacter
{
	GENERATED_BODY()

public:
	AERGuardian();

	/** 巡回点（レベル上のアクタを順に回る。空なら待機する） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float PatrolSpeed = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ChaseSpeed = 580.f;

	/** 剣が当たった時のダメージ */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ContactDamage = 25.f;

	/** 攻撃が終わってから、次の攻撃までの間隔（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float ContactCooldown = 1.6f;

	/** 見える距離 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SightRange = 1200.f;

	/** 視野の半角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SightHalfAngle = 60.f;

	/** この距離以内なら、視野の外でも気づく */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float NoticeRadius = 250.f;

	/** 見失ってから、探索を諦めて巡回へ戻るまでの時間（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float SearchTime = 4.f;

	/** 体力。小石を当てて少しずつ削れる */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "1"))
	float MaxHp = 100.f;

	UFUNCTION(BlueprintPure, Category = "Guardian")
	float GetHp() const { return Hp; }

	UFUNCTION(BlueprintPure, Category = "Guardian")
	bool IsBroken() const { return Hp <= 0.f; }

	/** その高さは頭か（頭に当てると大きく削れる） */
	bool IsHeadHeight(float WorldZ) const;

	/** 小石が当たった。0 になると崩れて消える */
	void TakePebbleHit(float Damage, const FVector& HitPoint, const FVector& ThrownFrom);

	/** 状態が変わった時（見た目や効果音の追加用） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian")
	void OnStateChangedBP(EERGuardianState NewState);

	/** 水場から呼ばれる。Multiplier が 1 未満なら遅くし、1 で解除する */
	void SetWaterSlow(const AActor* Source, float Multiplier);

	/** 水中で体が沈んで見える深さ（見た目だけ） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian")
	float WaterSinkDepth = 35.f;

	/** 攻撃を当てた直後の硬直中か（プレイヤーが逃げるための間） */
	bool IsRecovering() const;

	/** 攻撃の予告中、または攻撃中か */
	bool IsAttacking() const { return Attack != EERGuardianAttack::None; }

	UFUNCTION(BlueprintPure, Category = "Guardian")
	EERGuardianAttack GetAttack() const { return Attack; }

	/** 予告のたまり具合 0..1 */
	float GetAttackProgress() const;

	/** なぎ払いの予告の秒数（この間に赤い範囲から出れば避けられる） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack", meta = (ClampMin = "0.2"))
	float SweepWindup = 0.85f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float SweepRange = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float SweepHalfAngle = 65.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack", meta = (ClampMin = "0.2"))
	float SlamWindup = 1.15f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float SlamRange = 340.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack", meta = (ClampMin = "0.2"))
	float ChargeWindup = 0.95f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float ChargeHalfWidth = 95.f;
	/** 突進で走る最大の距離 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float ChargeDistance = 800.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float ChargeSpeed = 1600.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian|Attack")
	float ChargeCooldown = 7.f;

	/** 攻撃を当てた後に止まる秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "0"))
	float RecoverTime = 0.8f;

	/** 視野の端の遠い相手に気づくまでの秒数（近いほど速い） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Guardian", meta = (ClampMin = "0.1"))
	float NoticeTime = 1.3f;

	/** 移動速度を状態に合わせて切り替える */
	void SetChasing(bool bChasing);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** 石像兵の見た目（/Game/EmberRuins/Meshes の SM_Guard_ 系）。歩行アニメは Tick で手足の角度を動かして付ける */
	UPROPERTY()
	TObjectPtr<USceneComponent> Rig;
	UPROPERTY()
	TObjectPtr<USceneComponent> LegL;
	UPROPERTY()
	TObjectPtr<USceneComponent> LegR;
	UPROPERTY()
	TObjectPtr<USceneComponent> ArmL;
	UPROPERTY()
	TObjectPtr<USceneComponent> ArmR;
	UPROPERTY()
	TObjectPtr<USceneComponent> Head;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> EyeParts;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> EyeMids;

	/** 追跡中だけ赤く光る目 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UPointLightComponent> EyeLight;

	/** 床に出す攻撃範囲 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UERTelegraphComponent> Telegraph;

	/** 小石が当たる範囲。カプセルより高く、頭まで覆う */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> HitBox;

	/** 頭の上の ？ ！ と体力 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> Mark;

private:
	void AnimateBody(float DeltaSeconds);
	void UpdateMark();
	/** 体力が無くなった: 床へ崩れ落ちて消える */
	void BreakApart();

	float Hp = 100.f;
	/** 小石でのけぞる強さ 1..0 と、その向き */
	float Flinch = 0.f;
	float FlinchYaw = 0.f;
	float BreakTime = 0.f;

	void ApplySpeed();

	TMap<TWeakObjectPtr<const AActor>, float> WaterSources;
	float WaterMult = 1.f;
	float WaterSink = 0.f;
	bool bChasingNow = false;
	float WalkPhase = 0.f;
	bool bWasChasing = false;
	float NextContactTime = 0.f;
	double RecoverUntil = 0.0;
	EERGuardianAttack Attack = EERGuardianAttack::None;
	/** 最後に出した攻撃（振り抜いた後の姿勢に使う） */
	EERGuardianAttack LastAttack = EERGuardianAttack::None;
	/** 予告を始めてからの時間 */
	float AttackTime = 0.f;
	FVector AttackDirection = FVector::ForwardVector;
	/** これまでに近接攻撃をした回数（3 回に 1 回は叩きつけ） */
	int32 MeleeCount = 0;
	double NextChargeTime = 0.0;

	/** 突進中の状態 */
	bool bCharging = false;
	bool bChargeHit = false;
	float ChargeTime = 0.f;
	float ChargeLength = 0.f;
	FVector ChargeStart = FVector::ZeroVector;
	float SavedFriction = 0.f;
	float SavedBraking = 0.f;

	/** 剣の腕と体の角度（攻撃の動きをなめらかにつなぐ） */
	FRotator SwordArmRotation = FRotator::ZeroRotator;
	FRotator BodyRotation = FRotator::ZeroRotator;

	void UpdateAttack(float DeltaSeconds);
	/** 距離と間合いから、出せる攻撃を選んで予告を始める */
	void TryStartAttack(const class AERPlayerCharacter* Player);
	void StartAttack(EERGuardianAttack Kind, const FVector& Direction);
	void UpdateCharge(float DeltaSeconds, class AERPlayerCharacter* Player);
	void FinishAttack(float Recover);
	float GetWindup() const;
	/** まっすぐ突進できる距離（壁や岩の手前まで） */
	float FindChargeLength(const FVector& Direction) const;
	void SpawnDust(const FVector& Location, float Seconds);
	/** 剣や体が床を打った時の、砂煙と揺れ */
	void PlayImpact(const FVector& Ground, float ShakeStrength);
	FVector GetGround() const;
};
