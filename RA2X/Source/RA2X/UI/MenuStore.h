#pragma once

#include "CoreMinimal.h"

/**
 * 菜单页的本地持久化：存档槽位 + 设置项。
 *
 * 两个文件，都是纯 UTF-8 JSON，放在 Saved 目录下，方便排查与手工改：
 *   Saved/Saves/menu_saves.json    —— 6 个存档槽位
 *   Saved/Config/menu_settings.json —— 设置项
 */

/** 一个存档槽位。没占用时只剩下 SlotIndex 有意义 */
struct FSaveSlotData
{
	int32 SlotIndex = 0;
	bool bOccupied = false;
	FString CampaignName;
	FString FactionLabel;
	FString Duration;
	FString Date;
};

/** 设置项。默认值与设计稿一致，恢复默认按钮直接拿 Defaults() 覆盖 */
struct FMenuSettings
{
	/** 分辨率档位索引，取值 0..3 → 1280×720 / 1600×900 / 1920×1080 / 2560×1440 */
	int32 ResolutionIndex = 2;
	bool bFullscreen = true;
	bool bVSync = false;

	/** 画质档位 0..3 → 低 / 中 / 高 / 极高 */
	int32 QualityLevel = 2;

	/** 0..100 */
	int32 MasterVolume = 80;
	int32 MusicVolume = 70;
	int32 SfxVolume = 85;

	/** 镜头手感倍率 0.5..2.0 */
	float CameraMoveSpeed = 1.0f;
	float CameraZoomSpeed = 1.0f;

	/** 界面缩放 0.8..1.4 */
	float UIScale = 1.0f;

	/** 0 = 简体中文，1 = English */
	int32 LanguageIndex = 0;

	static FMenuSettings Defaults()
	{
		return FMenuSettings();
	}
};

namespace MenuStore
{
	/** 槽位总数 */
	constexpr int32 NumSaveSlots = 6;

	FString GetSavesPath();
	FString GetSettingsPath();

	/** 读存档列表。文件不存在或损坏时返回 6 个空槽位 */
	TArray<FSaveSlotData> LoadSaves();

	/** 整表写盘，返回是否成功 */
	bool SaveSaves(const TArray<FSaveSlotData>& Slots);

	/**
	 * 往指定槽位写一条存档（覆盖已有内容）。
	 * 演示用：战役名/阵营/时长来自调用方，日期取当前时间。
	 */
	bool WriteSaveSlot(int32 SlotIndex, const FString& CampaignName,
		const FString& FactionLabel, const FString& Duration);

	/** 清空指定槽位，真的从文件里移除 */
	bool DeleteSaveSlot(int32 SlotIndex);

	FMenuSettings LoadSettings();
	bool SaveSettings(const FMenuSettings& Settings);

	/**
	 * 让设置生效。
	 * bIncludeResolution=false 时只应用界面缩放与音量（启动自动读取时用，
	 * 避免一进菜单就把玩家的窗口分辨率改掉）。
	 */
	void ApplySettings(const FMenuSettings& Settings, bool bIncludeResolution);

	FIntPoint ResolutionFromIndex(int32 Index);
	FString ResolutionLabel(int32 Index);

	/** 画质档位中文名：低 / 中 / 高 / 极高 */
	const TCHAR* QualityLabel(int32 Index);
}
