// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedAnalogSlider.h"

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Slate/SSharedAnalogSlider.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedAnalogSlider)

#define LOCTEXT_NAMESPACE "SharedAnalogSlider"

USharedAnalogSlider::USharedAnalogSlider()
{
	// Starts as the native track, so the fill only shows once it is styled differently.
	FillBrush = GetWidgetStyle().NormalBarImage;

	// Menu sliders adjust on Left/Right immediately. Only the slider's own axis is consumed, so the other axis still
	// moves between rows.
	RequiresControllerLock = false;
}

TSharedRef<SWidget> USharedAnalogSlider::RebuildWidget()
{
	// Same construction as USlider, with the fill-painting Slate slider.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	TSharedRef<SSharedAnalogSlider> NewSlider = SNew(SSharedAnalogSlider)
		.Style(&GetWidgetStyle())
		.IsFocusable(IsFocusable)
		.OnMouseCaptureBegin(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleOnMouseCaptureBegin))
		.OnMouseCaptureEnd(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleOnMouseCaptureEnd))
		.OnControllerCaptureBegin(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleOnControllerCaptureBegin))
		.OnControllerCaptureEnd(BIND_UOBJECT_DELEGATE(FSimpleDelegate, HandleOnControllerCaptureEnd))
		.OnValueChanged(BIND_UOBJECT_DELEGATE(FOnFloatValueChanged, HandleOnValueChanged))
		.PreventThrottling(bPreventThrottling);
PRAGMA_ENABLE_DEPRECATION_WARNINGS

	MySlider = NewSlider;
	return NewSlider;
}

void USharedAnalogSlider::SynchronizeProperties()
{
	// Super remains authoritative for style, value, range, orientation, input, locking and controller capture.
	Super::SynchronizeProperties();
	if (!MySlider.IsValid())
	{
		return;
	}

	ApplyFillAppearance();

	const TSharedPtr<SSharedAnalogSlider> SharedAnalogSlider = StaticCastSharedPtr<SSharedAnalogSlider>(MySlider);
	SharedAnalogSlider->SetAnalogAdjustmentEnabled(bEnableAnalogAdjustment);
	SharedAnalogSlider->SetAnalogDeadZone(AnalogDeadZone);
	SharedAnalogSlider->SetAnalogFullRangeTime(AnalogFullRangeTime);
	SharedAnalogSlider->SetNavigationStepMultiplier(NavigationStepMultiplier);
}

void USharedAnalogSlider::SetAnalogAdjustmentEnabled(const bool bInEnabled)
{
	bEnableAnalogAdjustment = bInEnabled;
	SynchronizeProperties();
}

void USharedAnalogSlider::SetAnalogDeadZone(const float InDeadZone)
{
	AnalogDeadZone = FMath::Clamp(InDeadZone, 0.0f, 0.95f);
	SynchronizeProperties();
}

void USharedAnalogSlider::SetAnalogFullRangeTime(const float InSeconds)
{
	AnalogFullRangeTime = FMath::Max(InSeconds, 0.1f);
	SynchronizeProperties();
}

void USharedAnalogSlider::SetNavigationStepMultiplier(const float InMultiplier)
{
	NavigationStepMultiplier = FMath::Max(InMultiplier, 1.0f);
	SynchronizeProperties();
}

void USharedAnalogSlider::SetFillBrush(const FSlateBrush& InFillBrush)
{
	FillBrush = InFillBrush;
	ApplyFillAppearance();
}

void USharedAnalogSlider::SetFillColors(const FLinearColor InFillColor, const FLinearColor InHoveredFillColor, const FLinearColor InDisabledFillColor)
{
	FillColor = InFillColor;
	HoveredFillColor = InHoveredFillColor;
	DisabledFillColor = InDisabledFillColor;
	ApplyFillAppearance();
}

void USharedAnalogSlider::ApplyFillAppearance()
{
	// Appearance only: a full sync would also reapply the value, range and input settings.
	if (MySlider.IsValid())
	{
		StaticCastSharedPtr<SSharedAnalogSlider>(MySlider)->SetFillAppearance(&FillBrush, FillColor, HoveredFillColor, DisabledFillColor);
	}
}

#if WITH_EDITOR

const FText USharedAnalogSlider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
