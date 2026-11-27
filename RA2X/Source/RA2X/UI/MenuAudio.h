#pragma once

#include "CoreMinimal.h"
#include "Framework/SlateDelegates.h"

class UObject;

/**
 * 菜单 UI 音效种类。
 * 三个音效共用同一套音色（军用控制面板：机械咔哒 + 电子滴声），
 * 区别只在时长、音高走向与响度，见 Content/Audio/UI/*.wav。
 */
enum class EMenuUiSound : uint8
{
	/** 确认 / 进入：最响，两声上行电子滴 */
	Click,

	/** 焦点移动 / 悬停：极轻的一声高频短滴 */
	Hover,

	/** 返回 / 取消：下滑音，听感与确认相反 */
	Back,
};

/**
 * 菜单音效播放。
 *
 * 设计要点：
 * - 不依赖 UMG / SoundWave 资产，运行时直接读 Content/Audio/UI 下的散装 WAV，
 *   用 USoundWaveProcedural 播放，和本项目「纯 C++ Slate」的路线一致；
 * - WAV 读不到时（文件被删、打包漏带）自动回退到代码内置的程序化合成，
 *   保证菜单永远有声音；
 * - 每个音效预建 4 个 SoundWave 轮播，允许快速连点叠音，且对象常驻不泄漏；
 * - 音量跟随设置里的「音效音量」，主音量由 MenuStore::ApplySettings 走设备主音量。
 */
namespace MenuAudio
{
	/** 绑定世界上下文。由 AMainMenuPlayerController::BeginPlay 调用一次 */
	void Initialize(const UObject* WorldContextObject);

	/** 设置音效音量，取值 0..1。由 MenuStore::ApplySettings 调用 */
	void SetSfxVolume(float Volume01);

	/** 播放一次音效。无音频设备 / 无世界 / 音量为 0 时静默跳过 */
	void Play(EMenuUiSound Sound);

	/**
	 * 把按钮点击回调包一层：先播音效，再执行原回调。
	 * 所有菜单按钮统一走这里，避免每个页面各写一遍播放代码。
	 */
	FOnClicked WrapClick(FOnClicked Delegate, EMenuUiSound Sound = EMenuUiSound::Click);
}
