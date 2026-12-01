// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SSlider.h"

/**
 * Slate slider that keeps SSlider's native interaction and navigation while
 * painting an independent background track, filled track, and thumb.
 */
class SHAREDMENUWIDGETS_API SSharedAnalogSlider final : public SSlider
{
public:
	/** Sets the fill painted from the minimum to the thumb. The brush is owned by the UMG widget, as the native style is. */
	void SetFillAppearance(const FSlateBrush* InFillBrush, const FLinearColor& InFillColor, const FLinearColor& InHoveredFillColor, const FLinearColor& InDisabledFillColor);

	void SetAnalogAdjustmentEnabled(bool bInEnabled);
	void SetAnalogDeadZone(float InDeadZone);
	void SetAnalogFullRangeTime(float InSeconds);
	void SetNavigationStepMultiplier(float InMultiplier);

	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;

	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

private:
	const FSlateBrush* GetFillBrush() const;
	FLinearColor GetFillColor() const;
	void ResetAnalogAdjustmentState();

	const FSlateBrush* FillBrush = nullptr;
	FLinearColor FillColor = FLinearColor::White;
	FLinearColor HoveredFillColor = FLinearColor::White;
	FLinearColor DisabledFillColor = FLinearColor::White;
	bool bAnalogAdjustmentEnabled = true;
	float AnalogDeadZone = 0.25f;
	float AnalogFullRangeTime = 2.0f;
	float NavigationStepMultiplier = 1.0f;
	float AccumulatedAnalogDelta = 0.0f;
	float LastAnalogDirection = 0.0f;
};
