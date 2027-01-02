// EmberRuins - 床に出る攻撃範囲の予告（たまりきった瞬間に当たる）

#pragma once

#include "CoreMinimal.h"
#include "Components/DecalComponent.h"
#include "ERTelegraph.generated.h"

/** 範囲の形。扇は半角 180 度で円になる */
UENUM()
enum class EERTelegraphShape : uint8 { Fan, Line };

/** 見た目（M_Telegraph）と当たり判定の両方が、ここで設定した同じ値を使う */
UCLASS()
class UERTelegraphComponent : public UDecalComponent
{
	GENERATED_BODY()

public:
	UERTelegraphComponent();

	/** 扇（HalfAngle は度）を出す。180 なら円 */
	void ShowFan(const FVector& Ground, const FVector& Direction, float Range, float HalfAngle, const FLinearColor& Color);

	/** 前へ伸びる帯を出す */
	void ShowLine(const FVector& Ground, const FVector& Direction, float Length, float HalfWidth, const FLinearColor& Color);

	/** たまり具合 0..1。1 になったら当たる */
	void SetFill(float Fill);

	/** 当たった瞬間に明るく光らせ、少し残して消す */
	void Strike();

	void Hide();

	/** その位置が範囲の中か（高さは見ない） */
	bool Contains(const FVector& Location) const;

	/** 敵の攻撃に共通で使う、危険を示す色 */
	static const FLinearColor Danger;

private:
	void Show(EERTelegraphShape InShape, const FVector& Ground, const FVector& Direction, float InRange, float InHalf, const FLinearColor& Color);

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Mid;

	FTimerHandle HideTimer;
	EERTelegraphShape Shape = EERTelegraphShape::Fan;
	FVector Origin = FVector::ZeroVector;
	FVector Facing = FVector::ForwardVector;
	float Range = 0.f;
	/** 扇なら半角（ラジアン）、帯なら幅の半分 */
	float Half = 0.f;
};
