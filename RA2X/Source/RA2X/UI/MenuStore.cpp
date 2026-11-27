#include "MenuStore.h"
#include "MenuAudio.h"

#include "Dom/JsonObject.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	/** 4 档分辨率，索引即存档里的 ResolutionIndex */
	const FIntPoint GResolutions[] =
	{
		FIntPoint(1280, 720),
		FIntPoint(1600, 900),
		FIntPoint(1920, 1080),
		FIntPoint(2560, 1440)
	};

	constexpr int32 NumResolutions = UE_ARRAY_COUNT(GResolutions);

	/** 保证目录存在再写文件 */
	bool SaveJsonTo(const FString& Path, const TSharedRef<FJsonObject>& Root)
	{
		FString Serialized;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Serialized);

		if (!FJsonSerializer::Serialize(Root, Writer))
		{
			return false;
		}

		const FString Directory = FPaths::GetPath(Path);
		if (!Directory.IsEmpty())
		{
			IFileManager::Get().MakeDirectory(*Directory, true);
		}

		return FFileHelper::SaveStringToFile(Serialized, *Path,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	bool LoadJsonFrom(const FString& Path, TSharedPtr<FJsonObject>& OutRoot)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}

		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, OutRoot) && OutRoot.IsValid();
	}

	/** 从 JSON 对象取整数字段，缺字段时用默认值 */
	int32 ReadInt(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, int32 Fallback)
	{
		int32 Value = Fallback;
		if (Obj.IsValid() && Obj->TryGetNumberField(Key, Value))
		{
			return Value;
		}
		return Fallback;
	}

	bool ReadBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, bool bFallback)
	{
		bool bValue = bFallback;
		if (Obj.IsValid() && Obj->TryGetBoolField(Key, bValue))
		{
			return bValue;
		}
		return bFallback;
	}

	FString ReadString(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key)
	{
		FString Value;
		if (Obj.IsValid())
		{
			Obj->TryGetStringField(Key, Value);
		}
		return Value;
	}

	double ReadDouble(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, double Fallback)
	{
		double Value = Fallback;
		if (Obj.IsValid() && Obj->TryGetNumberField(Key, Value))
		{
			return Value;
		}
		return Fallback;
	}

	/** 6 个空槽位 */
	TArray<FSaveSlotData> MakeEmptySlots()
	{
		TArray<FSaveSlotData> Slots;
		Slots.Reserve(MenuStore::NumSaveSlots);

		for (int32 Index = 0; Index < MenuStore::NumSaveSlots; ++Index)
		{
			FSaveSlotData Slot;
			Slot.SlotIndex = Index;
			Slots.Add(Slot);
		}

		return Slots;
	}
}

namespace MenuStore
{
	FString GetSavesPath()
	{
		return FPaths::ProjectSavedDir() / TEXT("Saves/menu_saves.json");
	}

	FString GetSettingsPath()
	{
		return FPaths::ProjectSavedDir() / TEXT("Config/menu_settings.json");
	}

	TArray<FSaveSlotData> LoadSaves()
	{
		TArray<FSaveSlotData> Result = MakeEmptySlots();

		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFrom(GetSavesPath(), Root))
		{
			return Result;
		}

		const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
		if (!Root->TryGetArrayField(TEXT("slots"), Array) || !Array)
		{
			return Result;
		}

		for (const TSharedPtr<FJsonValue>& Value : *Array)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Entry) || !Entry)
			{
				continue;
			}

			FSaveSlotData Slot;
			Slot.SlotIndex = ReadInt(*Entry, TEXT("index"), 0);

			if (Slot.SlotIndex < 0 || Slot.SlotIndex >= NumSaveSlots)
			{
				continue;
			}

			Slot.bOccupied = ReadBool(*Entry, TEXT("occupied"), false);
			Slot.CampaignName = ReadString(*Entry, TEXT("campaign"));
			Slot.FactionLabel = ReadString(*Entry, TEXT("faction"));
			Slot.Duration = ReadString(*Entry, TEXT("duration"));
			Slot.Date = ReadString(*Entry, TEXT("date"));

			Result[Slot.SlotIndex] = Slot;
		}

		return Result;
	}

	bool SaveSaves(const TArray<FSaveSlotData>& Slots)
	{
		TArray<TSharedPtr<FJsonValue>> Array;

		for (const FSaveSlotData& Slot : Slots)
		{
			if (!Slot.bOccupied)
			{
				continue;
			}

			const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetNumberField(TEXT("index"), Slot.SlotIndex);
			Entry->SetBoolField(TEXT("occupied"), true);
			Entry->SetStringField(TEXT("campaign"), Slot.CampaignName);
			Entry->SetStringField(TEXT("faction"), Slot.FactionLabel);
			Entry->SetStringField(TEXT("duration"), Slot.Duration);
			Entry->SetStringField(TEXT("date"), Slot.Date);

			Array.Add(MakeShared<FJsonValueObject>(Entry));
		}

		const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("numSlots"), NumSaveSlots);
		Root->SetArrayField(TEXT("slots"), Array);

		return SaveJsonTo(GetSavesPath(), Root);
	}

	bool WriteSaveSlot(int32 SlotIndex, const FString& CampaignName,
		const FString& FactionLabel, const FString& Duration)
	{
		if (SlotIndex < 0 || SlotIndex >= NumSaveSlots)
		{
			return false;
		}

		TArray<FSaveSlotData> Slots = LoadSaves();

		FSaveSlotData& Slot = Slots[SlotIndex];
		Slot.SlotIndex = SlotIndex;
		Slot.bOccupied = true;
		Slot.CampaignName = CampaignName;
		Slot.FactionLabel = FactionLabel;
		Slot.Duration = Duration;
		Slot.Date = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"));

		return SaveSaves(Slots);
	}

	bool DeleteSaveSlot(int32 SlotIndex)
	{
		if (SlotIndex < 0 || SlotIndex >= NumSaveSlots)
		{
			return false;
		}

		TArray<FSaveSlotData> Slots = LoadSaves();

		FSaveSlotData& Slot = Slots[SlotIndex];
		Slot = FSaveSlotData();
		Slot.SlotIndex = SlotIndex;

		// 整表重写：未占用的槽位在 SaveSaves 里会被直接跳过，等于真的从文件移除
		return SaveSaves(Slots);
	}

	FMenuSettings LoadSettings()
	{
		FMenuSettings Settings;
		TSharedPtr<FJsonObject> Root;

		if (!LoadJsonFrom(GetSettingsPath(), Root))
		{
			return Settings;
		}

		Settings.ResolutionIndex = FMath::Clamp(ReadInt(Root, TEXT("resolution"), Settings.ResolutionIndex), 0, NumResolutions - 1);
		Settings.bFullscreen = ReadBool(Root, TEXT("fullscreen"), Settings.bFullscreen);
		Settings.bVSync = ReadBool(Root, TEXT("vsync"), Settings.bVSync);
		Settings.QualityLevel = FMath::Clamp(ReadInt(Root, TEXT("quality"), Settings.QualityLevel), 0, 3);
		Settings.MasterVolume = FMath::Clamp(ReadInt(Root, TEXT("masterVolume"), Settings.MasterVolume), 0, 100);
		Settings.MusicVolume = FMath::Clamp(ReadInt(Root, TEXT("musicVolume"), Settings.MusicVolume), 0, 100);
		Settings.SfxVolume = FMath::Clamp(ReadInt(Root, TEXT("sfxVolume"), Settings.SfxVolume), 0, 100);
		Settings.CameraMoveSpeed = static_cast<float>(FMath::Clamp(ReadDouble(Root, TEXT("cameraMove"), Settings.CameraMoveSpeed), 0.5, 2.0));
		Settings.CameraZoomSpeed = static_cast<float>(FMath::Clamp(ReadDouble(Root, TEXT("cameraZoom"), Settings.CameraZoomSpeed), 0.5, 2.0));
		Settings.UIScale = static_cast<float>(FMath::Clamp(ReadDouble(Root, TEXT("uiScale"), Settings.UIScale), 0.8, 1.4));
		Settings.LanguageIndex = FMath::Clamp(ReadInt(Root, TEXT("language"), Settings.LanguageIndex), 0, 1);

		return Settings;
	}

	bool SaveSettings(const FMenuSettings& Settings)
	{
		const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("resolution"), Settings.ResolutionIndex);
		Root->SetBoolField(TEXT("fullscreen"), Settings.bFullscreen);
		Root->SetBoolField(TEXT("vsync"), Settings.bVSync);
		Root->SetNumberField(TEXT("quality"), Settings.QualityLevel);
		Root->SetNumberField(TEXT("masterVolume"), Settings.MasterVolume);
		Root->SetNumberField(TEXT("musicVolume"), Settings.MusicVolume);
		Root->SetNumberField(TEXT("sfxVolume"), Settings.SfxVolume);
		Root->SetNumberField(TEXT("cameraMove"), Settings.CameraMoveSpeed);
		Root->SetNumberField(TEXT("cameraZoom"), Settings.CameraZoomSpeed);
		Root->SetNumberField(TEXT("uiScale"), Settings.UIScale);
		Root->SetNumberField(TEXT("language"), Settings.LanguageIndex);

		return SaveJsonTo(GetSettingsPath(), Root);
	}

	void ApplySettings(const FMenuSettings& Settings, bool bIncludeResolution)
	{
		// ---- 菜单 UI 音效音量：点击/悬停/返回音都乘这个系数 ----
		MenuAudio::SetSfxVolume(FMath::Clamp(Settings.SfxVolume / 100.0f, 0.0f, 1.0f));

		// ---- 界面缩放：直接改 Slate 全局缩放，立即生效 ----
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetApplicationScale(Settings.UIScale);
		}

		// ---- 主音量：SetTransientPrimaryVolume 只影响本次运行的瞬态主音量 ----
		if (GEngine)
		{
			if (FAudioDevice* Device = GEngine->GetMainAudioDeviceRaw())
			{
				Device->SetTransientPrimaryVolume(FMath::Clamp(Settings.MasterVolume / 100.0f, 0.0f, 1.0f));
			}
		}

		// ---- 画面：分辨率/全屏/垂直同步/画质走 GameUserSettings ----
		if (UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings())
		{
			if (bIncludeResolution)
			{
				const FIntPoint Resolution = ResolutionFromIndex(Settings.ResolutionIndex);
				UserSettings->SetScreenResolution(Resolution);
				UserSettings->SetFullscreenMode(Settings.bFullscreen
					? EWindowMode::Fullscreen
					: EWindowMode::Windowed);
				UserSettings->SetVSyncEnabled(Settings.bVSync);
				UserSettings->SetOverallScalabilityLevel(Settings.QualityLevel);
				UserSettings->ApplyResolutionSettings(false);
				UserSettings->ApplyNonResolutionSettings();
			}
			else
			{
				// 启动时不碰分辨率，只对齐垂直同步与画质的记录值
				UserSettings->SetVSyncEnabled(Settings.bVSync);
			}
		}
	}

	FIntPoint ResolutionFromIndex(int32 Index)
	{
		const int32 Clamped = FMath::Clamp(Index, 0, NumResolutions - 1);
		return GResolutions[Clamped];
	}

	FString ResolutionLabel(int32 Index)
	{
		const FIntPoint Resolution = ResolutionFromIndex(Index);
		return FString::Printf(TEXT("%d × %d"), Resolution.X, Resolution.Y);
	}

	const TCHAR* QualityLabel(int32 Index)
	{
		switch (FMath::Clamp(Index, 0, 3))
		{
		case 0:		return TEXT("低");
		case 1:		return TEXT("中");
		case 2:		return TEXT("高");
		default:	return TEXT("极高");
		}
	}
}
