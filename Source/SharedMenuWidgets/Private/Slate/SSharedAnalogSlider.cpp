// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Slate/SSharedAnalogSlider.h"

#include "InputCoreTypes.h"
#include "Input/NavigationReply.h"
#include "Misc/App.h"
#include "Rendering/DrawElements.h"

void SSharedAnalogSlider::SetFillAppearance(const FSlateBrush* InFillBrush, const FLinearColor& InFillColor, const FLinearColor& InHoveredFillColor, const FLinearColor& InDisabledFillColor)
{
	FillBrush = InFillBrush;
	FillColor = InFillColor;
	HoveredFillColor = InHoveredFillColor;
	DisabledFillColor = InDisabledFillColor;

	Invalidate(EInvalidateWidgetReason::Paint);
}

// The analog setters run on every SynchronizeProperties, so they reset the accumulated adjustment only on a real change.

void SSharedAnalogSlider::SetAnalogAdjustmentEnabled(const bool bInEnabled)
{
	if (bAnalogAdjustmentEnabled == bInEnabled)
	{
		return;
	}

	bAnalogAdjustmentEnabled = bInEnabled;
	ResetAnalogAdjustmentState();
}

void SSharedAnalogSlider::SetAnalogDeadZone(const float InDeadZone)
{
	const float NewDeadZone = FMath::Clamp(InDeadZone, 0.0f, 0.95f);
	if (AnalogDeadZone != NewDeadZone)
	{
		AnalogDeadZone = NewDeadZone;
		ResetAnalogAdjustmentState();
	}
}

void SSharedAnalogSlider::SetAnalogFullRangeTime(const float InSeconds)
{
	const float NewFullRangeTime = FMath::Max(InSeconds, 0.1f);
	if (AnalogFullRangeTime != NewFullRangeTime)
	{
		AnalogFullRangeTime = NewFullRangeTime;
		ResetAnalogAdjustmentState();
	}
}

void SSharedAnalogSlider::SetNavigationStepMultiplier(const float InMultiplier)
{
	NavigationStepMultiplier = FMath::Max(InMultiplier, 1.0f);
}

FReply SSharedAnalogSlider::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	const FKey AnalogKey = InAnalogInputEvent.GetKey();
	const bool bIsRelevantAxis = (Orientation == Orient_Horizontal && AnalogKey == EKeys::Gamepad_LeftX)
		|| (Orientation == Orient_Vertical && AnalogKey == EKeys::Gamepad_LeftY);

	if (!bAnalogAdjustmentEnabled
		|| !bIsRelevantAxis
		|| !IsInteractable()
		|| (bRequiresControllerLock && !bControllerInputCaptured))
	{
		return SSlider::OnAnalogValueChanged(MyGeometry, InAnalogInputEvent);
	}

	const float AnalogValue = InAnalogInputEvent.GetAnalogValue();
	const float AbsoluteAnalogValue = FMath::Abs(AnalogValue);
	if (AbsoluteAnalogValue <= AnalogDeadZone)
	{
		ResetAnalogAdjustmentState();
		return FReply::Handled();
	}

	const float Direction = FMath::Sign(AnalogValue);
	if (Direction != LastAnalogDirection)
	{
		AccumulatedAnalogDelta = 0.0f;
		LastAnalogDirection = Direction;
	}

	const float NormalizedStrength = FMath::GetMappedRangeValueClamped(FVector2f(AnalogDeadZone, 1.0f), FVector2f(0.0f, 1.0f), AbsoluteAnalogValue);
	// Smoothstep preserves precision near the dead zone and becomes more
	// responsive through the upper half of the stick range.
	const float AdjustedStrength = NormalizedStrength * NormalizedStrength * (3.0f - (2.0f * NormalizedStrength));
	const float ValueRange = FMath::Max(MaxValue - MinValue, 0.0f);
	const float DeltaSeconds = FMath::Max(static_cast<float>(FApp::GetDeltaTime()), 0.0f);
	const float FrameDelta = Direction * AdjustedStrength * (ValueRange / AnalogFullRangeTime) * DeltaSeconds;

	const float CurrentValue = GetValue();
	const float Step = FMath::Abs(StepSize.Get());
	float NewValue = CurrentValue;

	if (Step > UE_SMALL_NUMBER)
	{
		AccumulatedAnalogDelta += FrameDelta;
		const int32 CompletedSteps = FMath::FloorToInt(FMath::Abs(AccumulatedAnalogDelta) / Step);
		if (CompletedSteps > 0)
		{
			const float RequestedChange = FMath::Sign(AccumulatedAnalogDelta) * static_cast<float>(CompletedSteps) * Step;
			NewValue = FMath::Clamp(CurrentValue + RequestedChange, MinValue, MaxValue);

			const float AppliedChange = NewValue - CurrentValue;
			AccumulatedAnalogDelta -= AppliedChange;

			if (FMath::IsNearlyEqual(NewValue, MinValue) || FMath::IsNearlyEqual(NewValue, MaxValue))
			{
				AccumulatedAnalogDelta = 0.0f;
			}
		}
	}
	else
	{
		NewValue = FMath::Clamp(CurrentValue + FrameDelta, MinValue, MaxValue);
	}

	if (!FMath::IsNearlyEqual(NewValue, CurrentValue))
	{
		CommitValue(NewValue);
	}

	return FReply::Handled();
}

FNavigationReply SSharedAnalogSlider::OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent)
{
	// Locked or disabled: plain focus navigation. SSlider::OnNavigation is skipped too, since it changes the value
	// without checking the lock.
	if (!IsInteractable())
	{
		ResetAnalogAdjustmentState();
		return SLeafWidget::OnNavigation(MyGeometry, InNavigationEvent);
	}

	if (bControllerInputCaptured || !bRequiresControllerLock)
	{
		float Direction = 0.0f;
		if (Orientation == Orient_Horizontal)
		{
			if (InNavigationEvent.GetNavigationType() == EUINavigation::Left)
			{
				Direction = -1.0f;
			}
			else if (InNavigationEvent.GetNavigationType() == EUINavigation::Right)
			{
				Direction = 1.0f;
			}
		}
		else
		{
			if (InNavigationEvent.GetNavigationType() == EUINavigation::Down)
			{
				Direction = -1.0f;
			}
			else if (InNavigationEvent.GetNavigationType() == EUINavigation::Up)
			{
				Direction = 1.0f;
			}
		}

		if (Direction != 0.0f)
		{
			ResetAnalogAdjustmentState();

			const float NavigationStep = FMath::Abs(StepSize.Get()) * NavigationStepMultiplier;
			const float CurrentValue = GetValue();
			const float NewValue = FMath::Clamp(CurrentValue + (Direction * NavigationStep), MinValue, MaxValue);

			if (!FMath::IsNearlyEqual(CurrentValue, NewValue))
			{
				CommitValue(NewValue);
			}

			// Keep focus on the slider even when it has reached a boundary.
			return FNavigationReply::Stop();
		}
	}

	return SSlider::OnNavigation(MyGeometry, InNavigationEvent);
}

void SSharedAnalogSlider::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	ResetAnalogAdjustmentState();
	SSlider::OnFocusLost(InFocusEvent);
}

void SSharedAnalogSlider::ResetAnalogAdjustmentState()
{
	AccumulatedAnalogDelta = 0.0f;
	LastAnalogDirection = 0.0f;
}

int32 SSharedAnalogSlider::OnPaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	// Match SSlider's orientation convention: paint horizontally, then rotate
	// the resulting child geometry for a vertical slider.
	const float AllottedWidth = Orientation == Orient_Horizontal ? AllottedGeometry.GetLocalSize().X : AllottedGeometry.GetLocalSize().Y;
	const float AllottedHeight = Orientation == Orient_Horizontal ? AllottedGeometry.GetLocalSize().Y : AllottedGeometry.GetLocalSize().X;

	const FSlateBrush* ThumbImage = GetThumbImage();
	const FVector2f HandleSize = ThumbImage->ImageSize;
	const FVector2f HalfHandleSize = HandleSize * 0.5f;
	const bool bIndentHandle = GetIndentHandleAttribute().Get();
	const float Indentation = bIndentHandle ? HandleSize.X : 0.0f;
	const float SliderPercent = FMath::Clamp(GetNormalizedValue(), 0.0f, 1.0f);

	// These calculations deliberately match native SSlider so pointer
	// interaction and visual thumb placement use the same coordinate space.
	const float SliderLength = FMath::Max(AllottedWidth - (Indentation + HandleSize.X), 0.0f);
	const float SliderHandleOffset = SliderPercent * SliderLength;
	const float SliderY = AllottedHeight * 0.5f;
	const FVector2f HandleTopLeftPoint(SliderHandleOffset + (Indentation * 0.5f), SliderY - HalfHandleSize.Y);

	// Same track as native SSlider: inset by half the thumb, so Indent Handle keeps the thumb inside the track's ends.
	// The fill ends at the thumb center.
	const float TrackStart = FMath::Min(HalfHandleSize.X, AllottedWidth);
	const float TrackEnd = FMath::Max(AllottedWidth - HalfHandleSize.X, TrackStart);
	const float TrackWidth = TrackEnd - TrackStart;
	const float FillWidth = FMath::Clamp(HandleTopLeftPoint.X + HalfHandleSize.X - TrackStart, 0.0f, TrackWidth);
	const float BarThickness = FMath::Max(Style->BarThickness, 0.0f);

	FGeometry SliderGeometry = AllottedGeometry;
	if (Orientation == Orient_Vertical)
	{
		const FSlateRenderTransform SlateRenderTransform =
		TransformCast<FSlateRenderTransform>(Concatenate(Inverse(FVector2f(AllottedWidth, 0.0f)), FQuat2D(FMath::DegreesToRadians(-90.0f))));

		SliderGeometry = AllottedGeometry.MakeChild(
			FVector2f(AllottedWidth, AllottedHeight),
			FSlateLayoutTransform(),
			SlateRenderTransform,
			FVector2f::ZeroVector);
	}

	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	const ESlateDrawEffect DrawEffects = bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FLinearColor WidgetTint = InWidgetStyle.GetColorAndOpacityTint();
	const FVector2f BarTopLeft(TrackStart, SliderY - (BarThickness * 0.5f));

	const FSlateBrush* BarImage = GetBarImage();
	const FLinearColor BarColor = GetSliderBarColorAttribute().Get().GetColor(InWidgetStyle);
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		SliderGeometry.ToPaintGeometry(FVector2f(TrackWidth, BarThickness), FSlateLayoutTransform(BarTopLeft)),
		BarImage,
		DrawEffects,
		BarImage->GetTint(InWidgetStyle)
			* BarColor
			* WidgetTint);

	int32 HighestLayerId = LayerId;

	if (FillWidth > 0.0f)
	{
		const FSlateBrush* FillBarImage = GetFillBrush();
		const FLinearColor FillBarColor = GetFillColor();
		HighestLayerId = LayerId + 1;
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			HighestLayerId,
			SliderGeometry.ToPaintGeometry(FVector2f(FillWidth, BarThickness), FSlateLayoutTransform(BarTopLeft)),
			FillBarImage,
			DrawEffects,
			FillBarImage->GetTint(InWidgetStyle)
				* FillBarColor
				* WidgetTint);
	}

	HighestLayerId = LayerId + 2;
	const FLinearColor HandleColor = GetSliderHandleColorAttribute().Get().GetColor(InWidgetStyle);
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		HighestLayerId,
		SliderGeometry.ToPaintGeometry(HandleSize, FSlateLayoutTransform(HandleTopLeftPoint)),
		ThumbImage,
		DrawEffects,
		ThumbImage->GetTint(InWidgetStyle)
			* HandleColor
			* WidgetTint);

	return HighestLayerId;
}

const FSlateBrush* SSharedAnalogSlider::GetFillBrush() const
{
	return FillBrush ? FillBrush : GetBarImage();
}

FLinearColor SSharedAnalogSlider::GetFillColor() const
{
	if (!IsEnabled() || IsLocked())
	{
		return DisabledFillColor;
	}

	return IsHovered() ? HoveredFillColor : FillColor;
}
