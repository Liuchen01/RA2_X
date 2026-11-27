#include "MenuAudio.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	/** 每个音效的轮播实例数：短音效连点时留出叠加余量 */
	constexpr int32 PoolSize = 4;
	constexpr int32 NumSounds = 3;
	constexpr int32 FallbackSampleRate = 44100;

	/** 16-bit 单声道 PCM */
	struct FSfxBuffer
	{
		TArray<int16> Samples;
		int32 SampleRate = FallbackSampleRate;
	};

	TWeakObjectPtr<UWorld> GCachedWorld;
	float GSfxVolume = 0.85f;

	FSfxBuffer GBuffers[NumSounds];
	bool bBuffersReady[NumSounds] = { false, false, false };

	/** AddToRoot 常驻，进程生命周期内不释放；轮播使用，避免连点截断 */
	USoundWaveProcedural* GWavePool[NumSounds][PoolSize] = {};
	int32 GPoolCursor[NumSounds] = { 0, 0, 0 };

	int32 IndexOf(EMenuUiSound Sound)
	{
		return FMath::Clamp(static_cast<int32>(Sound), 0, NumSounds - 1);
	}

	const TCHAR* FileNameOf(EMenuUiSound Sound)
	{
		switch (Sound)
		{
		case EMenuUiSound::Hover: return TEXT("ui_hover.wav");
		case EMenuUiSound::Back:  return TEXT("ui_back.wav");
		default:                  return TEXT("ui_click.wav");
		}
	}

	/** 简易 WAV 解析：只认 16-bit / 单声道 / PCM，chunk 逐个跳过 */
	bool TryLoadWav(const FString& Path, FSfxBuffer& Out)
	{
		TArray<uint8> Raw;
		if (!FFileHelper::LoadFileToArray(Raw, *Path))
		{
			return false;
		}

		FMemoryReader Ar(Raw);
		uint32 Riff = 0, RiffSize = 0, WaveTag = 0;
		Ar << Riff; Ar << RiffSize; Ar << WaveTag;

		// 'RIFF' / 'WAVE'（小端）
		if (Riff != 0x46464952u || WaveTag != 0x45564157u)
		{
			return false;
		}

		uint16 FormatTag = 0, Channels = 0, BitsPerSample = 0;
		uint32 SampleRate = 0;
		TArray<uint8> Data;

		while (Ar.Tell() + 8 <= static_cast<int64>(Raw.Num()))
		{
			uint32 ChunkId = 0, ChunkSize = 0;
			Ar << ChunkId; Ar << ChunkSize;

			const int64 Next = Ar.Tell() + static_cast<int64>(ChunkSize) + (ChunkSize & 1u);
			if (Next > static_cast<int64>(Raw.Num()))
			{
				break;
			}

			if (ChunkId == 0x20746D66u && ChunkSize >= 16)		// 'fmt '
			{
				uint32 ByteRate = 0;
				uint16 BlockAlign = 0;
				Ar << FormatTag; Ar << Channels; Ar << SampleRate;
				Ar << ByteRate; Ar << BlockAlign; Ar << BitsPerSample;
			}
			else if (ChunkId == 0x61746164u)						// 'data'
			{
				Data.SetNumUninitialized(static_cast<int32>(ChunkSize));
				Ar.Serialize(Data.GetData(), static_cast<int64>(ChunkSize));
			}

			Ar.Seek(Next);
		}

		if (FormatTag != 1 || Channels != 1 || BitsPerSample != 16 || SampleRate == 0 || Data.Num() < 2)
		{
			return false;
		}

		const int32 Count = Data.Num() / static_cast<int32>(sizeof(int16));
		Out.Samples.SetNumUninitialized(Count);
		FMemory::Memcpy(Out.Samples.GetData(), Data.GetData(), Count * sizeof(int16));
		Out.SampleRate = static_cast<int32>(SampleRate);
		return true;
	}

	/**
	 * WAV 缺失时的兜底音色（与 tools/generate_ui_sfx.py 同一套思路的简化版）：
	 * 高通白噪声瞬态 + 带谐波的滴声 + 一点低频体。
	 */
	void SynthesizeFallback(EMenuUiSound Sound, FSfxBuffer& Out)
	{
		const int32 Idx = IndexOf(Sound);
		const int32 N = (Idx == 0) ? 6615 : (Idx == 1) ? 2426 : 5821;	// 150 / 55 / 132 ms
		const float Dur = static_cast<float>(N) / FallbackSampleRate;

		TArray<float> B;
		B.SetNumZeroed(N);

		// 机械按键瞬态
		uint32 Seed = 20261126u + static_cast<uint32>(Idx);
		auto Rnd = [&Seed]() -> float
		{
			Seed = Seed * 1664525u + 1013904223u;
			return (static_cast<float>(Seed >> 8) / 16777216.0f) * 2.0f - 1.0f;
		};
		const int32 NoiseLen = static_cast<int32>(FallbackSampleRate * (Idx == 1 ? 0.009f : 0.018f));
		float Prev = 0.0f;
		for (int32 i = 0; i < NoiseLen && i < N; ++i)
		{
			const float W = Rnd();
			const float HP = W - Prev * 0.86f;
			Prev = W;
			const float Decay = FMath::Exp(-static_cast<float>(i) / (FallbackSampleRate * 0.0035f));
			B[i] += HP * (Idx == 1 ? 0.20f : 0.48f) * Decay;
		}

		// 电子滴：Click 上行双音、Hover 单高频、Back 下滑
		const float F0 = (Idx == 0) ? 1046.5f : (Idx == 1) ? 1760.0f : 760.0f;
		const float F1 = (Idx == 2) ? 285.0f : F0;
		const float ToneDur = Dur * 0.72f;
		const float Amp = (Idx == 1) ? 0.16f : 0.27f;
		float Phase = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const float T = static_cast<float>(i) / FallbackSampleRate;
			if (T > ToneDur)
			{
				break;
			}
			const float U = T / ToneDur;
			const float F = F0 * FMath::Pow(F1 / F0, U);
			Phase += 2.0f * PI * F / FallbackSampleRate;
			const float S = FMath::Sin(Phase) + 0.22f * FMath::Sin(2.0f * Phase);
			B[i] += S * Amp * FMath::Exp(-T / (Dur * 0.28f));
		}

		// 低频重量感（悬停音不加）
		if (Idx != 1)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const float T = static_cast<float>(i) / FallbackSampleRate;
				B[i] += FMath::Sin(2.0f * PI * 150.0f * T)
					* 0.18f * FMath::Exp(-T / (Dur * 0.18f));
			}
		}

		const float Gain = (Idx == 1) ? 0.34f : (Idx == 2) ? 0.62f : 1.0f;
		Out.Samples.SetNumUninitialized(N);
		Out.SampleRate = FallbackSampleRate;
		for (int32 i = 0; i < N; ++i)
		{
			const float V = FMath::Clamp(B[i] * Gain, -1.0f, 1.0f);
			Out.Samples[i] = static_cast<int16>(V * 26000.0f);
		}
	}

	void EnsureBuffer(EMenuUiSound Sound)
	{
		const int32 Idx = IndexOf(Sound);
		if (bBuffersReady[Idx])
		{
			return;
		}
		bBuffersReady[Idx] = true;

		const FString Path = FPaths::Combine(FPaths::ProjectContentDir(),
			TEXT("Audio/UI"), FileNameOf(Sound));

		if (TryLoadWav(Path, GBuffers[Idx]))
		{
			return;
		}

		UE_LOG(LogTemp, Warning,
			TEXT("[MenuAudio] 未读到 %s，改用内置合成兜底（检查 Content/Audio/UI 是否随包分发）"), *Path);
		SynthesizeFallback(Sound, GBuffers[Idx]);
	}

	UWorld* ResolveWorld()
	{
		UWorld* World = GCachedWorld.Get();
		if (World)
		{
			return World;
		}

		// Initialize 未调用或关卡切换后的兜底：从引擎的世界上下文列表里找游戏世界
		if (GEngine)
		{
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE)
				{
					World = Ctx.World();
					if (World)
					{
						break;
					}
				}
			}
		}
		return World;
	}
}

void MenuAudio::Initialize(const UObject* WorldContextObject)
{
	if (WorldContextObject)
	{
		GCachedWorld = WorldContextObject->GetWorld();
	}

	// 启动时预读三个 WAV：既避免首次点击时的磁盘 IO 卡顿，
	// 也能在日志里尽早暴露「路径不对 / 打包漏带」的问题（会走内置合成兜底）。
	EnsureBuffer(EMenuUiSound::Click);
	EnsureBuffer(EMenuUiSound::Hover);
	EnsureBuffer(EMenuUiSound::Back);
}

void MenuAudio::SetSfxVolume(float Volume01)
{
	GSfxVolume = FMath::Clamp(Volume01, 0.0f, 1.0f);
}

void MenuAudio::Play(EMenuUiSound Sound)
{
	if (!GEngine || GSfxVolume <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// 鼠标快速扫过多行菜单时做节流，避免悬停音叠成一片
	if (Sound == EMenuUiSound::Hover)
	{
		static double LastHoverTime = -1.0;
		const double Now = FPlatformTime::Seconds();
		if (Now - LastHoverTime < 0.045)
		{
			return;
		}
		LastHoverTime = Now;
	}

	UWorld* World = ResolveWorld();
	if (!World || !GEngine->GetMainAudioDeviceRaw())
	{
		return;
	}

	EnsureBuffer(Sound);

	const int32 Idx = IndexOf(Sound);
	const FSfxBuffer& Buffer = GBuffers[Idx];
	if (Buffer.Samples.IsEmpty())
	{
		return;
	}

	// 轮播取一个实例；对象 AddToRoot 常驻，避免被 GC 回收导致播放中断
	USoundWaveProcedural*& Slot = GWavePool[Idx][GPoolCursor[Idx] % PoolSize];
	++GPoolCursor[Idx];
	if (!Slot)
	{
		Slot = NewObject<USoundWaveProcedural>(GetTransientPackage());
		Slot->AddToRoot();
	}

	USoundWaveProcedural* Wave = Slot;
	Wave->ResetAudio();
	Wave->NumChannels = 1;
	Wave->SetSampleRate(static_cast<uint32>(Buffer.SampleRate));
	Wave->Duration = static_cast<float>(Buffer.Samples.Num()) / static_cast<float>(Buffer.SampleRate);

	const int32 Bytes = Buffer.Samples.Num() * static_cast<int32>(sizeof(int16));
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Buffer.Samples.GetData()), Bytes);

	// 部分音频设备以 Float 生成 PCM，QueueAudio 会把 SampleByteSize 从 2 改成 4。
	// 此时必须改喂 float，否则 int16 数据会被当成 float 解析成噪声。
	if (Wave->SampleByteSize == 4)
	{
		TArray<float> FloatPcm;
		FloatPcm.SetNumUninitialized(Buffer.Samples.Num());
		for (int32 i = 0; i < Buffer.Samples.Num(); ++i)
		{
			FloatPcm[i] = static_cast<float>(Buffer.Samples[i]) / 32768.0f;
		}
		Wave->ResetAudio();
		Wave->QueueAudio(reinterpret_cast<const uint8*>(FloatPcm.GetData()),
			FloatPcm.Num() * static_cast<int32>(sizeof(float)));
	}

	UGameplayStatics::PlaySound2D(World, Wave, GSfxVolume);
}

FOnClicked MenuAudio::WrapClick(FOnClicked Delegate, EMenuUiSound Sound)
{
	return FOnClicked::CreateLambda([Delegate, Sound]() -> FReply
	{
		Play(Sound);
		return Delegate.IsBound() ? Delegate.Execute() : FReply::Handled();
	});
}
