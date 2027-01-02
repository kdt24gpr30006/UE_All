// EmberRuins - ゲームモード

#include "Ruins/Core/ERGameMode.h"
#include "Ruins/Core/ERGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/LightComponent.h"
#include "Ruins/AI/ERGuardian.h"
#include "Ruins/Gimmicks/ERFallingRock.h"
#include "Ruins/Items/ERCoinPickup.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"

AERGameMode::AERGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

// アクタの表示/非表示（ライトも含めて切り替える）
static void ERSetActorShown(AActor* Actor, bool bShown)
{
	Actor->SetActorHiddenInGame(!bShown);
	Actor->SetActorEnableCollision(bShown);
	TArray<ULightComponent*> Lights;
	Actor->GetComponents<ULightComponent>(Lights);
	for (ULightComponent* Light : Lights)
	{
		Light->SetVisibility(bShown);
	}
}

void AERGameMode::BeginPlay()
{
	Super::BeginPlay();

	// 金貨の総数。取得済みの金貨は自分で消えるので、記録と配置の両方から数える
	TSet<FName> CoinIds;
	if (const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		CoinIds = Progress->CollectedCoinIds;
	}
	for (TActorIterator<AERCoinPickup> It(GetWorld()); It; ++It)
	{
		CoinIds.Add(It->PickupId);
	}
	TotalCoins = CoinIds.Num();

	// 崩壊の時に増やす守護者の種類（それまでに全員倒されていても出せるように覚えておく）
	for (TActorIterator<AERGuardian> It(GetWorld()); It; ++It)
	{
		GuardianClass = It->GetClass();
		break;
	}

	// 崩壊後に現れる物（障害物、出口の光など）は、最初は隠しておく
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ERCollapseBlock")))
		{
			ERSetActorShown(*It, false);
		}
	}
}

void AERGameMode::ApplyCollapseChanges()
{
	TArray<AActor*> Ambush;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ERCollapseBlock")))
		{
			ERSetActorShown(*It, true);
		}
		else if (It->ActorHasTag(TEXT("ERCollapseOpen")))
		{
			ERSetActorShown(*It, false);
		}
		else if (It->ActorHasTag(TEXT("ERAmbush")))
		{
			Ambush.Add(*It);
		}
	}

	if (!GuardianClass)
	{
		return;
	}
	for (AActor* Point : Ambush)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		GetWorld()->SpawnActor<AERGuardian>(GuardianClass, Point->GetActorLocation() + FVector(0.f, 0.f, 100.f), Point->GetActorRotation(), Params);
	}
}

void AERGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 5 秒ごとに平均フレームレートをログへ出す（性能確認用）
	FpsTime += DeltaSeconds;
	++FpsFrames;
	if (FpsTime >= 5.f)
	{
		UE_LOG(LogTemp, Log, TEXT("EmberRuins: FPS avg %.1f, longest frame %.1f ms"), FpsFrames / FpsTime, FpsMaxDelta * 1000.f);
		FpsTime = 0.f;
		FpsFrames = 0;
		FpsMaxDelta = 0.f;
	}
	FpsMaxDelta = FMath::Max(FpsMaxDelta, DeltaSeconds);

	// 挑戦の合計時間（ポーズ中とタイトル画面では、この Tick 自体が止まる）
	if ((Phase == EERGamePhase::Playing || Phase == EERGamePhase::Collapsing) && !bEscaping)
	{
		if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
		{
			Progress->RunTime += DeltaSeconds;
		}
	}

	if (Phase != EERGamePhase::Collapsing || bEscaping)
	{
		return;
	}

	RockWait -= DeltaSeconds;
	if (RockWait <= 0.f)
	{
		RockWait = FMath::Lerp(RockIntervalEnd, RockIntervalStart, CollapseRemaining / CollapseDuration);
		DropRock();
	}

	CollapseRemaining = FMath::Max(0.f, CollapseRemaining - DeltaSeconds);
	if (CollapseRemaining <= 0.f)
	{
		// 時間切れ（ゲームオーバー後は SetPhase が以降の変更を無視する）
		SetPhase(EERGamePhase::GameOver);
	}
}

void AERGameMode::SetPhase(EERGamePhase NewPhase)
{
	// 終了状態からは戻らない（死亡処理やクリア処理の二重実行を防ぐ）
	if (Phase == NewPhase || Phase == EERGamePhase::GameOver || Phase == EERGamePhase::Cleared)
	{
		return;
	}

	Phase = NewPhase;
	if (Phase == EERGamePhase::GameOver)
	{
		if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
		{
			++Progress->Deaths;
		}
	}
	else if (Phase == EERGamePhase::Cleared)
	{
		FinishRun();
	}
	OnPhaseChanged.Broadcast(Phase);
}

void AERGameMode::NotifyPlayerDied()
{
	SetPhase(EERGamePhase::GameOver);
}

void AERGameMode::BeginEscape(AERPlayerCharacter* Player, const FVector& WalkTarget)
{
	if (bEscaping || Phase != EERGamePhase::Collapsing || !Player)
	{
		return;
	}

	bEscaping = true;
	Player->StartEscapeSequence(WalkTarget, EscapeDuration);

	GetWorldTimerManager().SetTimer(EscapeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		// 白い画面から結果画面へ戻していく
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.8f, FLinearColor::White, false, false);
			}
		}
		NotifyEscaped();
	}), EscapeDuration, false);
}

void AERGameMode::NotifyEscaped()
{
	SetPhase(EERGamePhase::Cleared);
}

void AERGameMode::NotifyTreasureTaken()
{
	if (bTreasureTaken)
	{
		return;
	}

	bTreasureTaken = true;
	CollapseRemaining = CollapseDuration;
	ApplyCollapseChanges();
	SetPhase(EERGamePhase::Collapsing);
}

void AERGameMode::RestartGame()
{
	if (UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance()))
	{
		if (Phase == EERGamePhase::Cleared)
		{
			// クリア後は新規開始
			Progress->DeleteSave();
		}
		else
		{
			// 死亡後は最後の灯火から（セーブが無ければ最初から）
			// 時間と倒れた回数は、巻き戻さずに続きから数える
			const float RunTime = Progress->RunTime;
			const int32 Deaths = Progress->Deaths;
			Progress->LoadProgress();
			Progress->RunTime = RunTime;
			Progress->Deaths = Deaths;
		}
	}

	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void AERGameMode::FinishRun()
{
	const UERGameInstance* Progress = Cast<UERGameInstance>(GetGameInstance());
	if (!Progress)
	{
		return;
	}
	Result.Time = Progress->RunTime;
	Result.Deaths = Progress->Deaths;
	Result.Coins = Progress->CollectedCoinIds.Num();
	Result.TotalCoins = TotalCoins;

	// 金貨 40 点、時間 30 点、倒れた回数 30 点（1 回につき -10）
	const float CoinRate = TotalCoins > 0 ? static_cast<float>(Result.Coins) / TotalCoins : 1.f;
	const float TimeRate = 1.f - FMath::Clamp((Result.Time - ParTime) / FMath::Max(SlowTime - ParTime, 1.f), 0.f, 1.f);
	Result.Score = FMath::RoundToInt32(CoinRate * 40.f + TimeRate * 30.f) + FMath::Max(0, 30 - Result.Deaths * 10);
	Progress->SubmitRecord(Result);
	UE_LOG(LogTemp, Log, TEXT("EmberRuins: Cleared time=%.1f deaths=%d coins=%d/%d score=%d"), Result.Time, Result.Deaths, Result.Coins, Result.TotalCoins, Result.Score);
}

void AERGameMode::DropRock()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ERDropRock), false, Player);
	const FVector From = Player->GetActorLocation();

	// 走り続けると当たる位置（少しばらつかせる）。壁の向こうになるなら、足元を狙う
	const FVector2D Spread = FMath::RandPointInCircle(180.f);
	FVector Target = From + Player->GetVelocity() * FVector(1.f, 1.f, 0.f) + FVector(Spread, 0.f);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, Target, ECC_Camera, Params))
	{
		Target = From;
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, Target, Target - FVector(0.f, 0.f, 800.f), ECC_Camera, Params))
	{
		GetWorld()->SpawnActor<AERFallingRock>(Hit.ImpactPoint, FRotator::ZeroRotator);
	}
}
