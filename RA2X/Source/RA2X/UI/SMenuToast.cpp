#include "SMenuToast.h"

#include "MenuStyle.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

void SMenuToast::Construct(const FArguments& InArgs)
{
	SetCanTick(true);
	SetVisibility(EVisibility::HitTestInvisible);
}

FVector2D SMenuToast::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D::ZeroVector;
}

void SMenuToast::Show(const FString& InMessage)
{
	Message = InMessage;
	Elapsed = 0.0f;
	bActive = true;
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SMenuToast::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	if (!bActive)
	{
		return;
	}

	Elapsed += InDeltaTime;

	if (Elapsed >= FadeIn + Hold + FadeOut)
	{
		bActive = false;
	}

	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SMenuToast::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace MenuStyle;

	if (!bActive || Message.IsEmpty())
	{
		return LayerId;
	}

	// 淡入 / 停留 / 淡出
	float Alpha01 = 1.0f;
	if (Elapsed < FadeIn)
	{
		Alpha01 = Elapsed / FadeIn;
	}
	else if (Elapsed > FadeIn + Hold)
	{
		Alpha01 = 1.0f - (Elapsed - FadeIn - Hold) / FadeOut;
	}
	Alpha01 = FMath::Clamp(Alpha01, 0.0f, 1.0f);

	if (Alpha01 <= 0.01f)
	{
		return LayerId;
	}

	const FVector2f Size = UE::Slate::CastToVector2f(AllottedGeometry.GetLocalSize());
	const FSlateFontInfo ToastFont = Font(13, 140);

	const TSharedRef<FSlateFontMeasure> MeasureService = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2D TextSize = MeasureService->Measure(Message, ToastFont);

	const float BoxWidth = FMath::Max(static_cast<float>(TextSize.X) + 52.0f, 180.0f);
	const float BoxHeight = FMath::Max(static_cast<float>(TextSize.Y) + 22.0f, 40.0f);
	const float BoxX = (Size.X - BoxWidth) * 0.5f;
	const float BoxY = Size.Y - 97.0f - BoxHeight;

	// 底板
	FSlateRoundedBoxBrush Panel(
		FLinearColor(0.0392f, 0.0431f, 0.0510f, 0.94f * Alpha01),
		0.0f,
		MenuStyle::Alpha(Accent, Alpha01),
		1.0f);

	FSlateDrawElement::MakeBox(
		OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2f(BoxWidth, BoxHeight), FSlateLayoutTransform(FVector2f(BoxX, BoxY))),
		&Panel, ESlateDrawEffect::None, FLinearColor::White);

	// 文字
	const FVector2f TextPos(BoxX + (BoxWidth - static_cast<float>(TextSize.X)) * 0.5f,
		BoxY + (BoxHeight - static_cast<float>(TextSize.Y)) * 0.5f);

	FillText(OutDrawElements, LayerId + 1, AllottedGeometry, TextPos,
		FVector2f(static_cast<float>(TextSize.X), static_cast<float>(TextSize.Y)),
		Message, ToastFont, Alpha(TextBright, Alpha01));

	return LayerId + 1;
}
