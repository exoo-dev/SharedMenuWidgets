// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "SharedColorPicker.generated.h"

class UEditableTextBox;
class UImage;
class USharedSlider;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedColorPickerColorChanged, FLinearColor, Color);

/**
 * Edits a color with hue, saturation, brightness and opacity sliders, a preview and an optional hex code.
 * Hue, saturation and brightness are the source of truth, in sRGB like the hex code, so hue survives greys and black.
 * Holds no confirmation: the owner reads GetColor to accept and calls RevertColor to cancel.
 * When the saturation, brightness or opacity slider's bar brush is a material, the picker sets its Hue, Saturation and
 * Brightness scalar parameters (0-1) on every change; the hue bar is fixed and left as authored.
 * Requires: HueSlider, SaturationSlider, BrightnessSlider, ColorPreview. Optional: OpacitySlider, HexTextBox.
 */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Color Picker")
class SHAREDMENUWIDGETS_API USharedColorPicker : public UUserWidget
{
	GENERATED_BODY()

public:
	USharedColorPicker(const FObjectInitializer& ObjectInitializer);

	/** Shows a linear color, clamped to 0-1, and remembers it for RevertColor. Never broadcasts. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Color Picker")
	void SetColor(FLinearColor InColor);

	/** The edited color, linear. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Color Picker")
	FLinearColor GetColor() const { return Color; }

	/** Returns to the color given to the last SetColor. Broadcasts OnColorChanged if it differs, so live previews follow. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Color Picker")
	void RevertColor();

	/** The edited color as #RRGGBB, or #RRGGBBAA when it is not opaque. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Color Picker")
	FString GetHexCode() const;

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Color Picker")
	void SetEditOpacity(bool bInEditOpacity);

	/** Player changes only, continuously while dragging. Code setters stay silent. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Color Picker|Events")
	FSharedColorPickerColorChanged OnColorChanged;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/**
	 * Initializes and updates what the Blueprint draws from the color, on every change including SetColor.
	 * Hue is in degrees (0-360); saturation, brightness and opacity are 0-1.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Color Picker")
	void OnColorStateChanged(FLinearColor InColor, float InHue, float InSaturation, float InBrightness, float InOpacity);

	/** Overridable counterpart of OnColorChanged, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Color Picker", meta = (DisplayName = "Color Changed"))
	void HandleColorChanged(FLinearColor InColor);

	/** Initial color, linear. Set at runtime with SetColor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Color Picker", meta = (ExposeOnSpawn = true))
	FLinearColor Color = FLinearColor::White;

	/** Shows OpacitySlider and reads alpha from typed hex codes. When off, the color keeps the alpha given to SetColor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetEditOpacity, Category = "Shared Color Picker")
	bool bEditOpacity = true;

	/** Hue in degrees, 0-360. The picker sets its range; step and formatting stay on the slider. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedSlider> HueSlider;

	/** Saturation in percent, 0-100. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedSlider> SaturationSlider;

	/** Brightness in percent, 0-100. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedSlider> BrightnessSlider;

	/** Opacity in percent, 0-100. Collapsed when Edit Opacity is off, so keep its label inside the slider widget. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<USharedSlider> OpacitySlider;

	/** Tinted with the color. Place a checkerboard behind it to show opacity. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UImage> ColorPreview;

	/** Optional hex code display and entry. A Shared Editable Text Box takes its font from a text style. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> HexTextBox;

private:
	/** Takes hue, saturation, brightness and opacity from a color, keeping the hue of greys and the saturation of black. */
	void ApplyLinearColor(const FLinearColor& InColor);
	void ApplySrgbColor(const FLinearColor& SrgbColor);

	/** The current hue, saturation, brightness and opacity as an sRGB color. */
	FLinearColor GetSrgbColor() const;

	/** Derives Color, then pushes every value to the sliders, hex code, preview, tracks and OnColorStateChanged. */
	void RefreshBoundWidgets();

	void RefreshHexText();
	void UpdateBarMaterial(USharedSlider* ColorSlider) const;
	bool TryParseHexCode(const FText& InText, FLinearColor& OutSrgbColor) const;

	/** Player change: Color Changed, then OnColorChanged. */
	void NotifyColorChanged();

	void BindSliders();
	void UnbindSliders();

	UFUNCTION()
	void HandleHueChanged(float InValue);

	UFUNCTION()
	void HandleSaturationChanged(float InValue);

	UFUNCTION()
	void HandleBrightnessChanged(float InValue);

	UFUNCTION()
	void HandleOpacityChanged(float InValue);

	UFUNCTION()
	void HandleHexTextCommitted(const FText& InText, ETextCommit::Type CommitMethod);

	/** Degrees, 0-360. */
	float Hue = 0.0f;

	/** 0-1, like Brightness and Opacity. */
	float Saturation = 0.0f;
	float Brightness = 1.0f;
	float Opacity = 1.0f;

	/** The color given to the last SetColor, linear. */
	FLinearColor OriginalColor = FLinearColor::White;
};
