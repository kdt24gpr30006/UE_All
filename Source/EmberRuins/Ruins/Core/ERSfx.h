// EmberRuins - 効果音の再生（自作の合成音を /Game/EmberRuins/Audio に置いている）

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

namespace ERSfx
{
	/** 名前（例: "SW_Relic"）の効果音を 2D で鳴らす。無ければ何もしない */
	inline void Play(const UObject* WorldContext, const TCHAR* Name, float Volume = 1.f)
	{
		const FString Path = FString::Printf(TEXT("/Game/EmberRuins/Audio/%s.%s"), Name, Name);
		if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path))
		{
			UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume);
		}
	}
}
