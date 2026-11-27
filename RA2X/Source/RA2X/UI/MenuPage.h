#pragma once

#include "CoreMinimal.h"

/**
 * 二级页面标识。
 * 主菜单不换控制器，只换挂在 GameViewport 上的页面控件，
 * 因此这枚举是导航栈的唯一依据。
 */
enum class EMenuPage : uint8
{
	Main,		// 主菜单
	Campaign,	// 自定义战役配置
	Codex,		// 阵营资产一览
	Saves,		// 存档
	Options		// 设置
};

namespace MenuPageUtil
{
	/** -menushot=<name> 的 name 解析，无法识别时返回 Main */
	inline EMenuPage FromCommandLineValue(const FString& Value)
	{
		const FString Lower = Value.ToLower();

		if (Lower == TEXT("campaign") || Lower == TEXT("custom"))
		{
			return EMenuPage::Campaign;
		}
		if (Lower == TEXT("codex") || Lower == TEXT("assets"))
		{
			return EMenuPage::Codex;
		}
		if (Lower == TEXT("saves") || Lower == TEXT("save"))
		{
			return EMenuPage::Saves;
		}
		if (Lower == TEXT("options") || Lower == TEXT("settings"))
		{
			return EMenuPage::Options;
		}

		return EMenuPage::Main;
	}
}
