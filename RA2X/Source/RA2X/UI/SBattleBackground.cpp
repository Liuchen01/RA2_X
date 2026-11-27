#include "SBattleBackground.h"

#include "MenuStyle.h"
#include "Rendering/DrawElementTypes.h"

void SBattleBackground::Construct(const FArguments& InArgs)
{
	SetCanTick(true);
}

FVector2D SBattleBackground::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(100.0f, 100.0f);
}

void SBattleBackground::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());

	Elapsed += InDeltaTime;

	if (!LastSize.Equals(Size, 1.0f))
	{
		LastSize = Size;
		SeedEmbers(Size);
	}

	for (FEmber& Ember : Embers)
	{
		Ember.Life += InDeltaTime * 60.0f;
		Ember.Pos.X += Ember.VelocityX;
		Ember.Pos.Y += Ember.VelocityY;

		if (Ember.Life > Ember.MaxLife || Ember.Pos.Y < -40.0f)
		{
			RespawnEmber(Ember, Size, false);
		}
	}

	// 背景是逐帧变化的（雷达旋转、粒子上升），必须主动请求重绘
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SBattleBackground::SeedEmbers(const FVector2f& Size)
{
	Embers.Reset();
	Embers.SetNum(46);

	for (FEmber& Ember : Embers)
	{
		RespawnEmber(Ember, Size, true);
	}
}

void SBattleBackground::RespawnEmber(FEmber& Ember, const FVector2f& Size, bool bSpreadVertically) const
{
	Ember.Pos.X = FMath::FRand() * FMath::Max(Size.X, 1.0f);
	Ember.Pos.Y = bSpreadVertically
		? FMath::FRand() * FMath::Max(Size.Y, 1.0f)
		: Size.Y + FMath::FRand() * 120.0f;

	Ember.Radius = FMath::FRand() * 1.7f + 0.35f;
	Ember.VelocityY = -(FMath::FRand() * 0.30f + 0.10f);
	Ember.VelocityX = (FMath::FRand() - 0.5f) * 0.22f;
	Ember.MaxLife = FMath::FRand() * 620.0f + 380.0f;
	Ember.Life = bSpreadVertically ? FMath::FRand() * Ember.MaxLife : 0.0f;
	Ember.Hue = (FMath::FRand() < 0.82f) ? 34.0f : 16.0f;
}

int32 SBattleBackground::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());
	if (Size.X < 2.0f || Size.Y < 2.0f)
	{
		return LayerId;
	}

	int32 Layer = LayerId;

	// 顺序与网页版一致：底色 → 光晕 → 网格 → 暗角 → 雷达 → 余烬 → 扫描线。
	// 暗角在雷达之前，否则会把右侧雷达压到几乎看不见（CSS 里雷达的层级也在 vignette 之上）。
	PaintBaseGradients(OutDrawElements, Layer++, AllottedGeometry, Size);
	PaintGrid(OutDrawElements, Layer++, AllottedGeometry, Size);
	PaintVignette(OutDrawElements, Layer++, AllottedGeometry, Size);
	PaintRadar(OutDrawElements, Layer++, AllottedGeometry, Size);
	PaintEmbers(OutDrawElements, Layer++, AllottedGeometry, Size);
	PaintScanlines(OutDrawElements, Layer++, AllottedGeometry, Size);

	return Layer;
}

void SBattleBackground::PaintBaseGradients(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	// 底色：CSS 是 ellipse 100% 100% at 50% 50%, #12141A 0% → #07080A 68%，
	// 即中心最亮、向四周变暗。用两段竖向渐变拼出同样的「中间亮」剖面：
	// 两段在 50% 处都取 BgCenter，端点严格对齐，否则衔接点会出现一条硬边。
	GradientRect(Out, Layer, G, FVector2f(0.0f, 0.0f), FVector2f(Size.X, Size.Y * 0.5f),
		Bg, BgCenter, EOrientation::Orient_Vertical);
	GradientRect(Out, Layer, G, FVector2f(0.0f, Size.Y * 0.5f), FVector2f(Size.X, Size.Y * 0.5f),
		BgCenter, Bg, EOrientation::Orient_Vertical);

	// 右侧暖色光晕 rgba(70,52,26,.30) @ 76% 44%
	RadialGlow(Out, Layer, G,
		FVector2f(Size.X * 0.76f, Size.Y * 0.44f),
		FVector2f(Size.X * 0.78f, Size.Y * 0.58f),
		FLinearColor(70.0f / 255.0f, 52.0f / 255.0f, 26.0f / 255.0f, 1.0f),
		0.30f, 30);

	// 左下暖色光晕 rgba(40,30,18,.34) @ 10% 86%
	RadialGlow(Out, Layer, G,
		FVector2f(Size.X * 0.10f, Size.Y * 0.86f),
		FVector2f(Size.X * 0.60f, Size.Y * 0.70f),
		FLinearColor(40.0f / 255.0f, 30.0f / 255.0f, 18.0f / 255.0f, 1.0f),
		0.34f, 26);
}

void SBattleBackground::PaintGrid(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	constexpr float Cell = 64.0f;
	// CSS 原值 0.045，但 Slate 这条线没有浏览器的亚像素抗锯齿加成，且会被暗角再压一层，
	// 所以取 0.065 让最终观感与网页版持平
	constexpr float BaseAlpha = 0.085f;

	const FVector2f MaskCenter(Size.X * 0.62f, Size.Y * 0.46f);
	const FVector2f MaskRadius(FMath::Max(Size.X * 0.72f, 1.0f), FMath::Max(Size.Y * 0.72f, 1.0f));

	// 与 CSS mask-image 一致：20% 以内全亮，78% 以外完全隐去
	auto MaskAt = [&MaskCenter, &MaskRadius](const FVector2f& P)
	{
		const float NX = (P.X - MaskCenter.X) / MaskRadius.X;
		const float NY = (P.Y - MaskCenter.Y) / MaskRadius.Y;
		const float Dist = FMath::Sqrt(NX * NX + NY * NY);
		const float T = FMath::Clamp((Dist - 0.20f) / 0.58f, 0.0f, 1.0f);
		const float Smooth = T * T * (3.0f - 2.0f * T);
		return 1.0f - Smooth;
	};

	// 网格整体缓慢漂移
	const float Drift = FMath::Fmod(Elapsed * 1.6f, Cell);

	constexpr int32 Steps = 22;

	// 竖线
	for (float X = Drift - Cell; X < Size.X + Cell; X += Cell)
	{
		TArray<FVector2f> Points;
		TArray<FLinearColor> Colors;
		Points.Reserve(Steps + 1);
		Colors.Reserve(Steps + 1);

		for (int32 Index = 0; Index <= Steps; ++Index)
		{
			const float Y = Size.Y * static_cast<float>(Index) / static_cast<float>(Steps);
			const FVector2f P(X, Y);
			Points.Add(P);
			Colors.Add(Alpha(Accent, BaseAlpha * MaskAt(P)));
		}

		StrokeFade(Out, Layer, G, Points, Colors, 1.0f);
	}

	// 横线
	for (float Y = Drift - Cell; Y < Size.Y + Cell; Y += Cell)
	{
		TArray<FVector2f> Points;
		TArray<FLinearColor> Colors;
		Points.Reserve(Steps + 1);
		Colors.Reserve(Steps + 1);

		for (int32 Index = 0; Index <= Steps; ++Index)
		{
			const float X = Size.X * static_cast<float>(Index) / static_cast<float>(Steps);
			const FVector2f P(X, Y);
			Points.Add(P);
			Colors.Add(Alpha(Accent, BaseAlpha * MaskAt(P)));
		}

		StrokeFade(Out, Layer, G, Points, Colors, 1.0f);
	}
}

void SBattleBackground::PaintRadar(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	// 与 CSS 的 right:-16vw / width:76vw / max-width:1050px 对应
	const float Radius = FMath::Min(Size.X * 0.38f, 525.0f);
	if (Radius < 8.0f)
	{
		return;
	}

	const FVector2f Center(Size.X * 1.16f - Radius, Size.Y * 0.5f);

	// 同心圆（CSS: 0.09 / 0.07 / 0.07，这里略提一档补偿 1px 线在 Slate 里的视觉衰减）
	const struct { float Scale; float Alpha; int32 Segments; } Rings[] =
	{
		{ 1.00f, 0.13f, 128 },
		{ 0.84f, 0.10f, 110 },
		{ 0.68f, 0.095f, 92 },
	};

	for (const auto& Ring : Rings)
	{
		const TArray<FVector2f> Points = CirclePoints(Center, Radius * Ring.Scale, Ring.Segments);
		Stroke(Out, Layer, G, Points, Alpha(Accent, Ring.Alpha), 1.2f);
	}

	// 扫描扇形：一圈 9 秒，锥形光带张角 62°，最亮处在 46°
	const float BaseAngle = FMath::Fmod(Elapsed / 9.0f, 1.0f) * 2.0f * PI;
	const float Span = FMath::DegreesToRadians(62.0f);

	constexpr int32 LineCount = 90;
	const float AngleStep = Span / static_cast<float>(LineCount - 1);
	const float Thickness = FMath::Max(2.0f, Radius * AngleStep * 1.15f);

	// 半径上的可见度，对应 mask 的 12% / 52% / 72%（12% 以内保持全亮，而不是从圆心才开始起亮）
	const float RadialT[6] = { 0.00f, 0.12f, 0.32f, 0.52f, 0.62f, 0.72f };
	const float RadialA[6] = { 1.00f, 1.00f, 0.85f, 0.50f, 0.22f, 0.00f };

	for (int32 Index = 0; Index < LineCount; ++Index)
	{
		const float T = static_cast<float>(Index) / static_cast<float>(LineCount - 1);

		float Profile;
		if (T < 0.42f)
		{
			Profile = 0.07f * (T / 0.42f);
		}
		else if (T < 0.74f)
		{
			Profile = 0.07f + 0.08f * ((T - 0.42f) / 0.32f);
		}
		else
		{
			Profile = 0.15f * (1.0f - (T - 0.74f) / 0.26f);
		}

		if (Profile <= 0.001f)
		{
			continue;
		}

		const float Angle = BaseAngle + AngleStep * static_cast<float>(Index);
		const FVector2f Dir(FMath::Cos(Angle), FMath::Sin(Angle));

		TArray<FVector2f> Points;
		TArray<FLinearColor> Colors;
		Points.Reserve(6);
		Colors.Reserve(6);

		for (int32 Step = 0; Step < 6; ++Step)
		{
			Points.Add(Center + Dir * (Radius * RadialT[Step]));
			Colors.Add(Alpha(Accent, Profile * RadialA[Step]));
		}

		StrokeFade(Out, Layer, G, Points, Colors, Thickness);
	}
}

void SBattleBackground::PaintEmbers(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	for (const FEmber& Ember : Embers)
	{
		const float T = FMath::Clamp(Ember.Life / FMath::Max(Ember.MaxLife, 1.0f), 0.0f, 1.0f);
		const float A = FMath::Sin(T * PI) * 0.52f;

		if (A <= 0.004f)
		{
			continue;
		}

		const FLinearColor Spark = (Ember.Hue > 30.0f)
			? FLinearColor(1.0f, 0.62f, 0.25f, 1.0f)
			: FLinearColor(1.0f, 0.36f, 0.18f, 1.0f);

		// 外层柔光
		const float GlowR = Ember.Radius * 4.0f;
		FillRect(Out, Layer, G,
			FVector2f(Ember.Pos.X - GlowR, Ember.Pos.Y - GlowR),
			FVector2f(GlowR * 2.0f, GlowR * 2.0f),
			Alpha(Spark, A * 0.18f));

		// 核心
		const float CoreR = FMath::Max(Ember.Radius * 0.75f, 0.6f);
		FillRect(Out, Layer, G,
			FVector2f(Ember.Pos.X - CoreR, Ember.Pos.Y - CoreR),
			FVector2f(CoreR * 2.0f, CoreR * 2.0f),
			Alpha(Spark, A));
	}
}

void SBattleBackground::PaintVignette(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	// 目标：CSS 的 radial-gradient(ellipse 118% 100% at 50% 50%, transparent 38%, rgba(0,0,0,.74) 100%)。
	// 用四条边渐变叠加近似。四条都跨过中线（56% / 44%），保证中线附近两条渐变都接近 0，
	// 叠加后过渡是连续的，不会像「各画一半」那样在中间留出一条亮带。
	const FLinearColor Dark = Alpha(FLinearColor(0.0f, 0.0f, 0.0f, 1.0f), 0.62f);
	const FLinearColor Clear(0.0f, 0.0f, 0.0f, 0.0f);

	// 上、下
	GradientRect(Out, Layer, G, FVector2f(0.0f, 0.0f), FVector2f(Size.X, Size.Y * 0.56f),
		Dark, Clear, EOrientation::Orient_Vertical);
	GradientRect(Out, Layer, G, FVector2f(0.0f, Size.Y * 0.44f), FVector2f(Size.X, Size.Y * 0.56f),
		Clear, Dark, EOrientation::Orient_Vertical);

	// 左、右（横向弱一些，避免把左侧标题区压得太闷）
	GradientRect(Out, Layer, G, FVector2f(0.0f, 0.0f), FVector2f(Size.X * 0.56f, Size.Y),
		Alpha(Dark, 0.48f), Clear, EOrientation::Orient_Horizontal);
	GradientRect(Out, Layer, G, FVector2f(Size.X * 0.44f, 0.0f), FVector2f(Size.X * 0.56f, Size.Y),
		Clear, Alpha(Dark, 0.48f), EOrientation::Orient_Horizontal);
}

void SBattleBackground::PaintScanlines(FSlateWindowElementList& Out, int32 Layer,
	const FGeometry& G, const FVector2f& Size) const
{
	using namespace MenuStyle;

	// CSS: rgba(0,0,0,.20) 1px 实线 / 2px 透明，整体 opacity .5 → 净 0.10 黑，周期 3px
	const FLinearColor ScanColor(0.0f, 0.0f, 0.0f, 0.10f);
	constexpr float ScanStep = 3.0f;

	TArray<FVector2f> Points;
	Points.Reserve(2);

	for (float Y = 0.0f; Y < Size.Y; Y += ScanStep)
	{
		Points.Reset();
		Points.Emplace(0.0f, Y);
		Points.Emplace(Size.X, Y);
		Stroke(Out, Layer, G, Points, ScanColor, 1.0f);
	}
}
