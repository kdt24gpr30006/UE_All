// EmberRuins - 共通の列挙型

#pragma once

#include "CoreMinimal.h"
#include "ERTypes.generated.h"

/** 鍵の種類 */
UENUM(BlueprintType)
enum class EERKeyType : uint8
{
	None	UMETA(DisplayName = "None"),
	Stone	UMETA(DisplayName = "Stone"),
	Bronze	UMETA(DisplayName = "Bronze"),
	Gold	UMETA(DisplayName = "Gold")
};

/** ゲームの進行フェーズ */
UENUM(BlueprintType)
enum class EERGamePhase : uint8
{
	Playing		UMETA(DisplayName = "Playing"),
	Collapsing	UMETA(DisplayName = "Collapsing"),
	GameOver	UMETA(DisplayName = "GameOver"),
	Cleared		UMETA(DisplayName = "Cleared")
};

/** 守護者の状態 */
UENUM(BlueprintType)
enum class EERGuardianState : uint8
{
	Patrolling	UMETA(DisplayName = "Patrolling"),
	Chasing		UMETA(DisplayName = "Chasing"),
	Searching	UMETA(DisplayName = "Searching")
};
