// EmberRuins - 松明のように揺らぐ点光源

#include "Ruins/Gimmicks/ERFlickerLight.h"
#include "Components/PointLightComponent.h"

AERFlickerLight::AERFlickerLight()
{
	PrimaryActorTick.bCanEverTick = true;

	// 実行時に明るさを変えるので、可動にしておく
	GetLightComponent()->SetMobility(EComponentMobility::Movable);
	GetLightComponent()->SetCastShadows(false);
}

void AERFlickerLight::BeginPlay()
{
	Super::BeginPlay();
	Phase = FMath::FRandRange(0.f, 100.f);
	GetLightComponent()->SetIntensity(BaseIntensity);
}

void AERFlickerLight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Phase += DeltaSeconds;
	// 速さの違う 2 つの波を重ねて、不規則な揺らぎにする
	const float Noise = 0.6f * FMath::Sin(Phase * 9.f) + 0.4f * FMath::Sin(Phase * 23.f + 1.7f);
	GetLightComponent()->SetIntensity(BaseIntensity * (1.f + FlickerAmount * Noise));
}
