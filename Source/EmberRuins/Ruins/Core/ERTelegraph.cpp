// EmberRuins - 攻撃範囲の予告

#include "Ruins/Core/ERTelegraph.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

const FLinearColor UERTelegraphComponent::Danger(1.f, 0.09f, 0.02f);

UERTelegraphComponent::UERTelegraphComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	// 持ち主が動いても、予告した場所に残す
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetVisibility(false);
}

void UERTelegraphComponent::ShowFan(const FVector& Ground, const FVector& Direction, float InRange, float HalfAngle, const FLinearColor& Color)
{
	Show(EERTelegraphShape::Fan, Ground, Direction, InRange, FMath::DegreesToRadians(HalfAngle), Color);
}

void UERTelegraphComponent::ShowLine(const FVector& Ground, const FVector& Direction, float Length, float HalfWidth, const FLinearColor& Color)
{
	Show(EERTelegraphShape::Line, Ground, Direction, Length, HalfWidth, Color);
}

void UERTelegraphComponent::Show(EERTelegraphShape InShape, const FVector& Ground, const FVector& Direction, float InRange, float InHalf, const FLinearColor& Color)
{
	Shape = InShape;
	Origin = Ground;
	Facing = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Range = InRange;
	Half = InHalf;
	if (!Mid)
	{
		Mid = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/EmberRuins/Materials/M_Telegraph.M_Telegraph")), this);
		SetDecalMaterial(Mid);
		SetFadeScreenSize(0.f);
	}
	if (Mid)
	{
		Mid->SetVectorParameterValue(TEXT("Origin"), FLinearColor(Origin));
		Mid->SetVectorParameterValue(TEXT("Facing"), FLinearColor(Facing));
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		Mid->SetScalarParameterValue(TEXT("Shape"), Shape == EERTelegraphShape::Fan ? 0.f : 1.f);
		Mid->SetScalarParameterValue(TEXT("Range"), Range);
		Mid->SetScalarParameterValue(TEXT("Half"), Half);
		Mid->SetScalarParameterValue(TEXT("Glow"), 1.5f);
	}
	// 真下へ投影する。薄くして、壁や柱にはほとんどかからないようにする
	DecalSize = FVector(45.f, Range + 20.f, Range + 20.f);
	SetWorldLocationAndRotation(Origin, FRotator(-90.f, 0.f, 0.f));
	SetFill(0.f);
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HideTimer);
	}
	SetVisibility(true);
	MarkRenderStateDirty();
}

void UERTelegraphComponent::SetFill(float Fill)
{
	if (Mid)
	{
		Mid->SetScalarParameterValue(TEXT("Fill"), FMath::Clamp(Fill, 0.f, 1.f));
	}
}

void UERTelegraphComponent::Strike()
{
	SetFill(1.f);
	if (Mid)
	{
		Mid->SetScalarParameterValue(TEXT("Glow"), 6.f);
	}
	GetWorld()->GetTimerManager().SetTimer(HideTimer, this, &UERTelegraphComponent::Hide, 0.12f, false);
}

void UERTelegraphComponent::Hide()
{
	SetVisibility(false);
}

bool UERTelegraphComponent::Contains(const FVector& Location) const
{
	const FVector Delta = Location - Origin;
	const double Forward = Delta.X * Facing.X + Delta.Y * Facing.Y;
	const double Side = Delta.Y * Facing.X - Delta.X * Facing.Y;
	if (Shape == EERTelegraphShape::Line)
	{
		return Forward >= 0.0 && Forward <= Range && FMath::Abs(Side) <= Half;
	}
	return Delta.SizeSquared2D() <= FMath::Square(Range) && FMath::Abs(FMath::Atan2(Side, Forward)) <= Half + UE_KINDA_SMALL_NUMBER;
}
