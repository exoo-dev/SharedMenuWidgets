// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "SharedSlider.generated.h"

class UEditableTextBox;
class UMaterialInstanceDynamic;
class USlider;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedSliderValueChanged, float, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedSliderHighlightChanged, bool, bIsHighlighted);

/**
 * Slider with an optional value text box, kept in sync both ways.
 * Range, step, parsing, clamping and formatting are native; the Blueprint owns layout and appearance.
 * Requires: Slider. Optional: ValueTextBox.
 */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Slider")
class SHAREDMENUWIDGETS_API USharedSlider : public UUserWidget
{
	GENERATED_BODY()

public:
	USharedSlider(const FObjectInitializer& ObjectInitializer);

	virtual void SetIsEnabled(bool bInIsEnabled) override;

	/** Controls whether the value text box accepts typed input. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetTextBoxEditable(bool bInEditable);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	bool IsTextBoxEditable() const { return bTextBoxEditable; }

	/** Clamps to range and updates the slider and the text box. Never broadcasts. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetValue(float InValue);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	float GetValue() const { return Value; }

	/** Sets both range bounds atomically. Inverted bounds are reordered. Never broadcasts, even when it clamps. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetRange(float InMinValue, float InMaxValue);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	float GetMinValue() const { return MinValue; }

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	float GetMaxValue() const { return MaxValue; }

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetStepSize(float InStepSize);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	float GetStepSize() const { return StepSize; }

	/** Sets the displayed fractional digits, from 0 to 20; the minimum is capped at the maximum. Zero maximum shows whole numbers. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	void SetFractionalDigits(int32 InMinimumFractionalDigits, int32 InMaximumFractionalDigits);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	int32 GetMinimumFractionalDigits() const { return MinimumFractionalDigits; }

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	int32 GetMaximumFractionalDigits() const { return MaximumFractionalDigits; }

	/**
	 * A dynamic instance of the bar's material, created on the first call and assigned to every bar brush that used that
	 * material. Null when the bar brush is not a material.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Slider")
	UMaterialInstanceDynamic* GetDynamicBarMaterial();

	/** True while the slider is hovered or in the focus path, and enabled. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	bool IsHighlighted() const { return bIsHighlighted; }

	/** True while the slider is held by the mouse or captured by a controller. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Slider")
	bool IsDragging() const { return bMouseCaptured || bControllerCaptured; }

	/** Player-driven changes only, continuously while dragging. Code setters stay silent. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Slider|Events")
	FSharedSliderValueChanged OnValueChanged;

	/** A player change is complete: mouse released after a drag, a keyboard or gamepad step, or committed text. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Slider|Events")
	FSharedSliderValueChanged OnValueCommitted;

	UPROPERTY(BlueprintAssignable, Category = "Shared Slider|Events")
	FSharedSliderHighlightChanged OnHighlightChanged;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	/** Initializes appearance and updates it on transitions. Enabled reports this widget's own flag. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Slider")
	void OnAppearanceStateChanged(bool bInHighlighted, bool bInDragging, bool bInEnabled);

	/** Overridable counterpart of OnValueChanged, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Slider", meta = (DisplayName = "Value Changed"))
	void HandleValueChanged(float InValue);

	/** Overridable counterpart of OnValueCommitted, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Slider", meta = (DisplayName = "Value Committed"))
	void HandleValueCommitted(float InValue);

	/** Whether the value text box accepts typed input. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetTextBoxEditable, Category = "Shared Slider|Value")
	bool bTextBoxEditable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetValue, Category = "Shared Slider|Value", meta = (ExposeOnSpawn = true))
	float Value = 0.0f;

	/** Set at runtime with SetRange, which keeps both bounds and the value consistent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Slider|Value")
	float MinValue = 0.0f;

	/** Set at runtime with SetRange, which keeps both bounds and the value consistent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Slider|Value")
	float MaxValue = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetStepSize, Category = "Shared Slider|Value", meta = (ClampMin = "0.0"))
	float StepSize = 0.01f;

	/** Set at runtime with SetFractionalDigits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Slider|Formatting", meta = (ClampMin = "0", ClampMax = "20"))
	int32 MinimumFractionalDigits = 0;

	/** Set at runtime with SetFractionalDigits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Slider|Formatting", meta = (ClampMin = "0", ClampMax = "20"))
	int32 MaximumFractionalDigits = 2;

	/** Required interaction surface. Use a Shared Analog Slider for stick adjustment and a fill, or a native Slider. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USlider> Slider;

	/** Optional value display and entry. A Shared Editable Text Box takes its font from a text style. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> ValueTextBox;

private:
	void SynchronizeBoundWidgets();
	void RefreshValueText();
	bool TryParseValue(const FText& InText, float& OutValue) const;
	float ClampToRange(float InValue) const;

	/** Player change: Value Changed, then OnValueChanged. */
	void NotifyValueChanged();

	/** Completed player change: Value Committed, then OnValueCommitted. */
	void NotifyValueCommitted();

	void UpdateAppearance(bool bForceAppearanceUpdate);

	UFUNCTION()
	void HandleSliderValueChanged(float InValue);

	UFUNCTION()
	void HandleSliderMouseCaptureBegin();

	UFUNCTION()
	void HandleSliderMouseCaptureEnd();

	UFUNCTION()
	void HandleSliderControllerCaptureBegin();

	UFUNCTION()
	void HandleSliderControllerCaptureEnd();

	UFUNCTION()
	void HandleValueTextCommitted(const FText& InText, ETextCommit::Type CommitMethod);

	/** Set while pushing this widget's values into the slider, so its change delegate is not mistaken for user input. */
	bool bSynchronizingWidgets = false;

	bool bMouseCaptured = false;
	bool bControllerCaptured = false;

	/** Set when the player moves the value during a mouse drag, so release commits only a player change. */
	bool bPlayerChangedDuringDrag = false;

	bool bPointerOver = false;
	bool bInFocusPath = false;
	bool bIsHighlighted = false;
	bool bLastEnabled = true;
};
