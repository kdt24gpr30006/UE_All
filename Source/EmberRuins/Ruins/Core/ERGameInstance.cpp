// EmberRuins - ゲームインスタンス

#include "Ruins/Core/ERGameInstance.h"
#include "Ruins/Core/ERSaveGame.h"
#include "Ruins/Core/ERRecordSave.h"
#include "Ruins/Player/ERPlayerCharacter.h"
#include "Ruins/Player/ERHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"

const FString UERGameInstance::SaveSlotName = TEXT("EmberRuinsSlot");

namespace
{
	FString GetSaveFilePath()
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (UERGameInstance::SaveSlotName + TEXT(".sav"));
	}

	FString GetChecksumFilePath()
	{
		return GetSaveFilePath() + TEXT(".chk");
	}

	/** 保存直後のセーブファイルのチェックサムを、別ファイルに書く */
	void WriteChecksum()
	{
		TArray<uint8> Bytes;
		if (FFileHelper::LoadFileToArray(Bytes, *GetSaveFilePath()))
		{
			FFileHelper::SaveStringToFile(FString::Printf(TEXT("%u"), FCrc::MemCrc32(Bytes.GetData(), Bytes.Num())), *GetChecksumFilePath());
		}
	}

	/**
	 * セーブファイルが壊れていないか、エンジンに読ませる前に確かめる。
	 * 壊れたデータをそのまま読み込むと、エンジン内部で異常終了することがあるため。
	 */
	bool IsSaveFileSound()
	{
		TArray<uint8> Bytes;
		FString Expected;
		if (!FFileHelper::LoadFileToArray(Bytes, *GetSaveFilePath()) || Bytes.Num() < 16
			|| !FFileHelper::LoadFileToString(Expected, *GetChecksumFilePath()))
		{
			return false;
		}

		// 先頭が GVAS（UE のセーブデータの印）で、チェックサムが一致すること
		const bool bHeaderOk = Bytes[0] == 'G' && Bytes[1] == 'V' && Bytes[2] == 'A' && Bytes[3] == 'S';
		return bHeaderOk && Expected == FString::Printf(TEXT("%u"), FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()));
	}
}

void UERGameInstance::Init()
{
	Super::Init();

	// 起動時に、前回の続きを読み込む（無ければ新規）
	LoadProgress();
}

void UERGameInstance::ResetProgress()
{
	OwnedKeys.Empty();
	CollectedRelicIds.Empty();
	UsedPickupIds.Empty();
	OpenedDoorIds.Empty();
	CollectedCoinIds.Empty();
	RunTime = 0.f;
	Deaths = 0;
	LastSavePointId = NAME_None;
	bPendingRestore = false;
}

bool UERGameInstance::SaveProgress(const AERPlayerCharacter* Player, FName SavePointId)
{
	if (!Player)
	{
		return false;
	}

	UERSaveGame* Data = Cast<UERSaveGame>(UGameplayStatics::CreateSaveGameObject(UERSaveGame::StaticClass()));
	if (!Data)
	{
		return false;
	}

	LastSavePointId = SavePointId;

	Data->PlayerTransform = Player->GetActorTransform();
	Data->CurrentHp = Player->GetHealth()->GetCurrentHp();
	Data->MaxHp = Player->GetHealth()->GetMaxHp();
	Data->OwnedKeys = OwnedKeys;
	Data->CollectedRelicIds = CollectedRelicIds;
	Data->UsedPickupIds = UsedPickupIds;
	Data->OpenedDoorIds = OpenedDoorIds;
	Data->CollectedCoinIds = CollectedCoinIds;
	Data->RunTime = RunTime;
	Data->Deaths = Deaths;
	Data->LastSavePointId = LastSavePointId;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Data, SaveSlotName, 0);
	if (bSaved)
	{
		WriteChecksum();
	}
	return bSaved;
}

bool UERGameInstance::LoadProgress()
{
	ResetProgress();

	if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		return false;
	}

	if (!IsSaveFileSound())
	{
		// 壊れている: 読み込まずに捨てて、新規扱いにする
		UE_LOG(LogTemp, Warning, TEXT("EmberRuins: セーブデータが壊れているため破棄しました"));
		UGameplayStatics::DeleteGameInSlot(SaveSlotName, 0);
		IFileManager::Get().Delete(*GetChecksumFilePath());
		return false;
	}

	const UERSaveGame* Data = Cast<UERSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
	if (!Data || Data->Version != 1)
	{
		// 壊れている、または版が違う場合は新規扱い
		return false;
	}

	OwnedKeys = Data->OwnedKeys;
	CollectedRelicIds = Data->CollectedRelicIds;
	UsedPickupIds = Data->UsedPickupIds;
	OpenedDoorIds = Data->OpenedDoorIds;
	CollectedCoinIds = Data->CollectedCoinIds;
	RunTime = Data->RunTime;
	Deaths = Data->Deaths;
	LastSavePointId = Data->LastSavePointId;

	SavedTransform = Data->PlayerTransform;
	// 瀕死で保存しても、復活直後に倒れ続けないよう、体力は半分以上で復活する
	SavedHp = FMath::Max(Data->CurrentHp, Data->MaxHp * 0.5f);
	bPendingRestore = true;
	return true;
}

void UERGameInstance::DeleteSave()
{
	UGameplayStatics::DeleteGameInSlot(SaveSlotName, 0);
	IFileManager::Get().Delete(*GetChecksumFilePath());
	ResetProgress();
}

bool UERGameInstance::ConsumePendingRestore(FTransform& OutTransform, float& OutHp)
{
	if (!bPendingRestore)
	{
		return false;
	}

	OutTransform = SavedTransform;
	OutHp = SavedHp;
	bPendingRestore = false;
	return true;
}

static const TCHAR* ERRecordSlot = TEXT("EmberRuinsRecord");

UERRecordSave* UERGameInstance::LoadRecord() const
{
	UERRecordSave* Record = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(ERRecordSlot, 0))
	{
		Record = Cast<UERRecordSave>(UGameplayStatics::LoadGameFromSlot(ERRecordSlot, 0));
	}
	return Record ? Record : NewObject<UERRecordSave>();
}

void UERGameInstance::SubmitRecord(FERRunResult& Result) const
{
	UERRecordSave* Record = LoadRecord();
	Result.bNewBestTime = Record->ClearCount == 0 || Result.Time < Record->BestTime;
	Result.bNewBestScore = Record->ClearCount == 0 || Result.Score > Record->BestScore;
	if (Result.bNewBestTime)
	{
		Record->BestTime = Result.Time;
	}
	if (Result.bNewBestScore)
	{
		Record->BestScore = Result.Score;
	}
	++Record->ClearCount;
	SaveRecord(Record);
}

void UERGameInstance::SaveRecord(UERRecordSave* Record) const
{
	UGameplayStatics::SaveGameToSlot(Record, ERRecordSlot, 0);
}
