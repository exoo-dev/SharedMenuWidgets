// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedColorPicker.h"

#include "ColorManagement/TransferFunctions.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Controls/SharedSlider.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedColorPicker)

namespace SharedColorPickerPrivate
{
	constexpr float MaxHue = 360.0f;
	constexpr float PercentScale = 100.0f;

	const FName HueParameterName(TEXT("Hue"));
	const FName SaturationParameterName(TEXT("Saturation"));
	const FName BrightnessParameterName(TEXT("Brightness"));
}

USharedColorPicker::USharedColorPicker(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Focusable wrapper: navigation lands here, then focus is redirected to the hue slider.
	SetIsFocusable(true);
}

void USharedColorPicker::NativePreConstruct()
{
	Super::NativePreConstruct();

	// The designer preview follows the property; at runtime the color already set is kept.
	if (IsDesignTime())
	{
		ApplyLinearColor(Color);
	}
	RefreshBoundWidgets();
}

void USharedColorPicker::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Once, at creation: a color set before construct, or kept across a re-construct, must not be reset.
	SetColor(Color);
}

void USharedColorPicker::NativeConstruct()
{
	Super::NativeConstruct();

	BindSliders();
	if (HexTextBox)
	{
		HexTextBox->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleHexTextCommitted);
	}

	if (HueSlider)
	{
		SetDesiredFocusWidget(HueSlider);
	}

	RefreshBoundWidgets();
}

void USharedColorPicker::NativeDestruct()
{
	UnbindSliders();
	if (HexTextBox)
	{
		HexTextBox->OnTextCommitted.RemoveDynamic(this, &ThisClass::HandleHexTextCommitted);
	}

	Super::NativeDestruct();
}

void USharedColorPicker::BindSliders()
{
	if (HueSlider)
	{
		HueSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleHueChanged);
	}
	if (SaturationSlider)
	{
		SaturationSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSaturationChanged);
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleBrightnessChanged);
	}
	if (OpacitySlider)
	{
		OpacitySlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleOpacityChanged);
	}
}

void USharedColorPicker::UnbindSliders()
{
	if (HueSlider)
	{
		HueSlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleHueChanged);
	}
	if (SaturationSlider)
	{
		SaturationSlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleSaturationChanged);
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleBrightnessChanged);
	}
	if (OpacitySlider)
	{
		OpacitySlider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleOpacityChanged);
	}
}

void USharedColorPicker::SetColor(const FLinearColor InColor)
{
	OriginalColor = InColor;
	ApplyLinearColor(InColor);
	RefreshBoundWidgets();
}

void USharedColorPicker::RevertColor()
{
	const FLinearColor PreviousColor = Color;
	ApplyLinearColor(OriginalColor);
	RefreshBoundWidgets();

	if (Color != PreviousColor)
	{
		NotifyColorChanged();
	}
}

FString USharedColorPicker::GetHexCode() const
{
	const FColor Quantized = GetSrgbColor().QuantizeRound();
	const FString Hex = Quantized.ToHex();
	return TEXT("#") + (Quantized.A == 255 ? Hex.Left(6) : Hex);
}

void USharedColorPicker::SetEditOpacity(const bool bInEditOpacity)
{
	bEditOpacity = bInEditOpacity;
	RefreshBoundWidgets();
}

void USharedColorPicker::ApplyLinearColor(const FLinearColor& InColor)
{
	// The picker edits displayable colors: HDR values are clamped before encoding.
	FLinearColor SrgbColor = UE::Color::Encode(UE::Color::EEncoding::sRGB, InColor.GetClamped());
	SrgbColor.A = FMath::Clamp(InColor.A, 0.0f, 1.0f);
	ApplySrgbColor(SrgbColor);
}

void USharedColorPicker::ApplySrgbColor(const FLinearColor& SrgbColor)
{
	// In the result, R is the hue, G the saturation and B the brightness.
	const FLinearColor HSV = SrgbColor.LinearRGBToHSV();

	// Greys have no hue and black has no saturation either: keeping the previous ones stops those sliders from jumping
	// when brightness or saturation passes through zero.
	if (HSV.B > 0.0f && HSV.G > 0.0f)
	{
		Hue = HSV.R;
	}
	if (HSV.B > 0.0f)
	{
		Saturation = HSV.G;
	}
	Brightness = HSV.B;
	Opacity = SrgbColor.A;
}

FLinearColor USharedColorPicker::GetSrgbColor() const
{
	FLinearColor SrgbColor = FLinearColor(Hue, Saturation, Brightness).HSVToLinearRGB();
	SrgbColor.A = Opacity;
	return SrgbColor;
}

void USharedColorPicker::RefreshBoundWidgets()
{
	using namespace SharedColorPickerPrivate;

	const FLinearColor SrgbColor = GetSrgbColor();
	Color = UE::Color::Decode(UE::Color::EEncoding::sRGB, SrgbColor);
	Color.A = Opacity;

	// Slider setters are silent, so pushing values here never comes back as a player change.
	if (HueSlider)
	{
		HueSlider->SetRange(0.0f, MaxHue);
		HueSlider->SetValue(Hue);
	}
	if (SaturationSlider)
	{
		SaturationSlider->SetRange(0.0f, PercentScale);
		SaturationSlider->SetValue(Saturation * PercentScale);
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->SetRange(0.0f, PercentScale);
		BrightnessSlider->SetValue(Brightness * PercentScale);
	}
	if (OpacitySlider)
	{
		OpacitySlider->SetRange(0.0f, PercentScale);
		OpacitySlider->SetValue(Opacity * PercentScale);
		OpacitySlider->SetVisibility(bEditOpacity ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (ColorPreview)
	{
		ColorPreview->SetColorAndOpacity(Color);
	}

	UpdateBarMaterial(SaturationSlider);
	UpdateBarMaterial(BrightnessSlider);
	UpdateBarMaterial(OpacitySlider);

	RefreshHexText();
	OnColorStateChanged(Color, Hue, Saturation, Brightness, Opacity);
}

void USharedColorPicker::RefreshHexText()
{
	if (HexTextBox)
	{
		HexTextBox->SetText(FText::FromString(GetHexCode()));
	}
}

void USharedColorPicker::UpdateBarMaterial(USharedSlider* ColorSlider) const
{
	using namespace SharedColorPickerPrivate;

	// Null when the bar brush is not a material: a plain texture bar simply stays as drawn.
	UMaterialInstanceDynamic* Material = ColorSlider ? ColorSlider->GetDynamicBarMaterial() : nullptr;
	if (!Material)
	{
		return;
	}

	Material->SetScalarParameterValue(HueParameterName, Hue / MaxHue);
	Material->SetScalarParameterValue(SaturationParameterName, Saturation);
	Material->SetScalarParameterValue(BrightnessParameterName, Brightness);
}

bool USharedColorPicker::TryParseHexCode(const FText& InText, FLinearColor& OutSrgbColor) const
{
	FString Hex = InText.ToString();
	Hex.TrimStartAndEndInline();
	Hex.RemoveFromStart(TEXT("#"));

	// FColor::FromHex reads any character as a digit, so the whole code is checked first.
	if (Hex.Len() != 3 && Hex.Len() != 6 && Hex.Len() != 8)
	{
		return false;
	}
	for (const TCHAR Character : Hex)
	{
		if (!FChar::IsHexDigit(Character))
		{
			return false;
		}
	}

	// Hex digits are sRGB, so they are scaled to 0-1 without decoding.
	const FColor Parsed = FColor::FromHex(Hex);
	OutSrgbColor = FLinearColor(Parsed.R / 255.0f, Parsed.G / 255.0f, Parsed.B / 255.0f);

	// A code without alpha only changes the color, never the opacity.
	OutSrgbColor.A = Hex.Len() == 8 && bEditOpacity ? Parsed.A / 255.0f : Opacity;
	return true;
}

void USharedColorPicker::NotifyColorChanged()
{
	// Captured before Blueprint code that may change the color again.
	const FLinearColor ChosenColor = Color;
	HandleColorChanged(ChosenColor);
	OnColorChanged.Broadcast(ChosenColor);
}

void USharedColorPicker::HandleHueChanged(const float InValue)
{
	Hue = FMath::Clamp(InValue, 0.0f, SharedColorPickerPrivate::MaxHue);
	RefreshBoundWidgets();
	NotifyColorChanged();
}

void USharedColorPicker::HandleSaturationChanged(const float InValue)
{
	Saturation = FMath::Clamp(InValue / SharedColorPickerPrivate::PercentScale, 0.0f, 1.0f);
	RefreshBoundWidgets();
	NotifyColorChanged();
}

void USharedColorPicker::HandleBrightnessChanged(const float InValue)
{
	Brightness = FMath::Clamp(InValue / SharedColorPickerPrivate::PercentScale, 0.0f, 1.0f);
	RefreshBoundWidgets();
	NotifyColorChanged();
}

void USharedColorPicker::HandleOpacityChanged(const float InValue)
{
	Opacity = FMath::Clamp(InValue / SharedColorPickerPrivate::PercentScale, 0.0f, 1.0f);
	RefreshBoundWidgets();
	NotifyColorChanged();
}

void USharedColorPicker::HandleHexTextCommitted(const FText& InText, ETextCommit::Type CommitMethod)
{
	static_cast<void>(CommitMethod);

	// Anything that is not a complete hex code is rejected and the current code shown again.
	FLinearColor SrgbColor;
	if (!TryParseHexCode(InText, SrgbColor))
	{
		RefreshHexText();
		return;
	}

	// Committing the code already shown, e.g. on focus loss, must not round the color to 8 bits per channel.
	if (SrgbColor.QuantizeRound() == GetSrgbColor().QuantizeRound())
	{
		RefreshHexText();
		return;
	}

	// Typed by the player: broadcast, unlike SetColor from code.
	const FLinearColor PreviousColor = Color;
	ApplySrgbColor(SrgbColor);
	RefreshBoundWidgets();

	if (Color != PreviousColor)
	{
		NotifyColorChanged();
	}
}
