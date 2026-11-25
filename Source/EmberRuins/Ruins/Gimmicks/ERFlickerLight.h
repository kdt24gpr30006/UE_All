// EmberRuins - 松明のように揺らぐ点光源

#pragma once

#include "CoreMinimal.h"
#include "Engine/PointLight.h"
#include "ERFlickerLight.generated.h"

UCLASS()
class AERFlickerLight : public APointLight
{
	GENERATED_BODY()

public:
	AERFlickerLight();

	/** 基準の明るさ */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flicker")
	float BaseIntensity = 250.f;

	/** 揺らぎの幅（0.2 なら ±20%） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flicker", meta = (ClampMin = "0", ClampMax = "1"))
	float FlickerAmount = 0.25f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	float Phase = 0.f;
};
