// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Slider.h"
#include "Styling/SlateBrush.h"
#include "SharedAnalogSlider.generated.h"

/**
 * Slider that paints a fill between the minimum and the thumb, over the native track.
 *
 * Track and thumb use the native Style. Value, range, step size, orientation, focusability, locking and
 * controller-capture behavior remain inherited USlider properties.
 */
UCLASS(PrioritizeCategories = "Shared Analog Slider", meta = (Category = "Shared Menu Widgets", DisplayName = "Shared Analog Slider"))
class SHAREDMENUWIDGETS_API USharedAnalogSlider : public USlider
{
	GENERATED_BODY()

public:
	USharedAnalogSlider();

	virtual void SynchronizeProperties() override;

	/** Enables or disables magnitude-sensitive left-stick value adjustment. */
	UFUNCTION(BlueprintSetter, Category = "SharedMenuWidgets|Slider|Input")
	void SetAnalogAdjustmentEnabled(bool bInEnabled);

	/** Returns whether magnitude-sensitive left-stick adjustment is enabled. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider|Input")
	bool IsAnalogAdjustmentEnabled() const
	{
		return bEnableAnalogAdjustment;
	}

	/** Sets the normalized stick dead zone used by analog adjustment. */
	UFUNCTION(BlueprintSetter, Category = "SharedMenuWidgets|Slider|Input")
	void SetAnalogDeadZone(float InDeadZone);

	/** Sets the approximate time required to traverse the complete range at full stick tilt. */
	UFUNCTION(BlueprintSetter, Category = "SharedMenuWidgets|Slider|Input")
	void SetAnalogFullRangeTime(float InSeconds);

	/** Sets the StepSize multiplier used by discrete keyboard and gamepad navigation. */
	UFUNCTION(BlueprintSetter, Category = "SharedMenuWidgets|Slider|Input")
	void SetNavigationStepMultiplier(float InMultiplier);

	/** Sets the brush painted from the minimum to the thumb. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetFillBrush(const FSlateBrush& InFillBrush);

	/** Sets the fill tints for the normal, hovered and disabled or locked states. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetFillColors(FLinearColor InFillColor, FLinearColor InHoveredFillColor, FLinearColor InDisabledFillColor);

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Pushes the fill to the live Slate slider without a full property sync. */
	void ApplyFillAppearance();

	/** Painted from the minimum to the thumb, over the track, at the track's thickness. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Analog Slider|Fill")
	FSlateBrush FillBrush;

	/** Fill tint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Analog Slider|Fill")
	FLinearColor FillColor = FLinearColor::White;

	/** Fill tint while the slider is hovered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Analog Slider|Fill")
	FLinearColor HoveredFillColor = FLinearColor::White;

	/** Fill tint while the slider is disabled or locked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Analog Slider|Fill")
	FLinearColor DisabledFillColor = FLinearColor::White;

	/** Whether the focused slider responds directly to its orientation's left-stick axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetAnalogAdjustmentEnabled, Category = "Shared Analog Slider|Input")
	bool bEnableAnalogAdjustment = true;

	/** Stick magnitude ignored before analog slider adjustment begins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetAnalogDeadZone, Category = "Shared Analog Slider|Input", meta = (ClampMin = "0.0", ClampMax = "0.95", UIMin = "0.0", UIMax = "0.95"))
	float AnalogDeadZone = 0.25f;

	/** Approximate seconds required to traverse the complete value range at full stick tilt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetAnalogFullRangeTime, Category = "Shared Analog Slider|Input", meta = (ClampMin = "0.1", UIMin = "0.1"))
	float AnalogFullRangeTime = 2.0f;

	/** Multiplies StepSize for discrete navigation without changing mouse or text precision. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetNavigationStepMultiplier, Category = "Shared Analog Slider|Input", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float NavigationStepMultiplier = 1.0f;
};
