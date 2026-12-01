// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedSlider.h"

#include "Components/EditableTextBox.h"
#include "Components/Slider.h"
#include "Internationalization/Culture.h"
#include "Internationalization/FastDecimalFormat.h"
#include "Internationalization/Internationalization.h"
#include "Materials/MaterialInstanceDynamic.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedSlider)

USharedSlider::USharedSlider(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Focusable wrapper: navigation lands here, then focus is redirected to the slider
	// (SetDesiredFocusWidget) so the slider handles Left/Right value changes.
	SetIsFocusable(true);
}

void USharedSlider::NativePreConstruct()
{
	Super::NativePreConstruct();
	SynchronizeBoundWidgets();
	UpdateAppearance(true);
}

void USharedSlider::NativeConstruct()
{
	Super::NativeConstruct();

	if (Slider)
	{
		Slider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSliderValueChanged);
		Slider->OnMouseCaptureBegin.AddUniqueDynamic(this, &ThisClass::HandleSliderMouseCaptureBegin);
		Slider->OnMouseCaptureEnd.AddUniqueDynamic(this, &ThisClass::HandleSliderMouseCaptureEnd);
		Slider->OnControllerCaptureBegin.AddUniqueDynamic(this, &ThisClass::HandleSliderControllerCaptureBegin);
		Slider->OnControllerCaptureEnd.AddUniqueDynamic(this, &ThisClass::HandleSliderControllerCaptureEnd);

		// Redirect focus to the slider (not the text box) when this widget is navigated to.
		SetDesiredFocusWidget(Slider);
	}

	if (ValueTextBox)
	{
		ValueTextBox->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleValueTextCommitted);
	}

	SynchronizeBoundWidgets();
	UpdateAppearance(true);
}

void USharedSlider::NativeDestruct()
{
	if (Slider)
	{
		Slider->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleSliderValueChanged);
		Slider->OnMouseCaptureBegin.RemoveDynamic(this, &ThisClass::HandleSliderMouseCaptureBegin);
		Slider->OnMouseCaptureEnd.RemoveDynamic(this, &ThisClass::HandleSliderMouseCaptureEnd);
		Slider->OnControllerCaptureBegin.RemoveDynamic(this, &ThisClass::HandleSliderControllerCaptureBegin);
		Slider->OnControllerCaptureEnd.RemoveDynamic(this, &ThisClass::HandleSliderControllerCaptureEnd);
	}

	if (ValueTextBox)
	{
		ValueTextBox->OnTextCommitted.RemoveDynamic(this, &ThisClass::HandleValueTextCommitted);
	}

	// A drag interrupted by removal is not committed; Blueprint events must not run during teardown.
	bMouseCaptured = false;
	bControllerCaptured = false;
	bPlayerChangedDuringDrag = false;
	bPointerOver = false;
	bInFocusPath = false;
	bIsHighlighted = false;

	Super::NativeDestruct();
}

void USharedSlider::SetIsEnabled(const bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);
	UpdateAppearance(false);
}

void USharedSlider::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bPointerOver = true;
	UpdateAppearance(false);
}

void USharedSlider::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bPointerOver = false;
	UpdateAppearance(false);
}

void USharedSlider::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	bInFocusPath = true;
	UpdateAppearance(false);
}

void USharedSlider::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bInFocusPath = false;
	UpdateAppearance(false);
}

void USharedSlider::UpdateAppearance(const bool bForceAppearanceUpdate)
{
	const bool bEnabled = GetIsEnabled();
	const bool bShouldBeHighlighted = bEnabled && (bPointerOver || bInFocusPath);

	bool bStateChanged = bLastEnabled != bEnabled;
	bLastEnabled = bEnabled;

	if (bIsHighlighted != bShouldBeHighlighted)
	{
		bIsHighlighted = bShouldBeHighlighted;
		OnHighlightChanged.Broadcast(bIsHighlighted);
		bStateChanged = true;
	}

	if (bStateChanged || bForceAppearanceUpdate)
	{
		OnAppearanceStateChanged(bIsHighlighted, IsDragging(), bEnabled);
	}
}

void USharedSlider::SetTextBoxEditable(const bool bInEditable)
{
	bTextBoxEditable = bInEditable;
	if (ValueTextBox)
	{
		ValueTextBox->SetIsReadOnly(!bTextBoxEditable);
	}
}

void USharedSlider::SetValue(const float InValue)
{
	Value = ClampToRange(InValue);
	SynchronizeBoundWidgets();
}

void USharedSlider::SetRange(const float InMinValue, const float InMaxValue)
{
	MinValue = FMath::Min(InMinValue, InMaxValue);
	MaxValue = FMath::Max(InMinValue, InMaxValue);

	Value = ClampToRange(Value);
	SynchronizeBoundWidgets();
}

void USharedSlider::SetStepSize(const float InStepSize)
{
	StepSize = FMath::Max(InStepSize, 0.0f);
	SynchronizeBoundWidgets();
}

void USharedSlider::SetFractionalDigits(const int32 InMinimumFractionalDigits, const int32 InMaximumFractionalDigits)
{
	MaximumFractionalDigits = FMath::Clamp(InMaximumFractionalDigits, 0, 20);
	MinimumFractionalDigits = FMath::Clamp(InMinimumFractionalDigits, 0, MaximumFractionalDigits);
	RefreshValueText();
}

UMaterialInstanceDynamic* USharedSlider::GetDynamicBarMaterial()
{
	if (!Slider)
	{
		return nullptr;
	}

	FSliderStyle Style = Slider->GetWidgetStyle();
	UMaterialInterface* Material = Cast<UMaterialInterface>(Style.NormalBarImage.GetResourceObject());
	if (!Material)
	{
		return nullptr;
	}

	if (UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(Material))
	{
		return DynamicMaterial;
	}

	// The hovered and disabled bars follow only when they shared the normal bar's material.
	UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(Material, this);
	for (FSlateBrush* BarImage : { &Style.NormalBarImage, &Style.HoveredBarImage, &Style.DisabledBarImage })
	{
		if (BarImage->GetResourceObject() == Material)
		{
			BarImage->SetResourceObject(DynamicMaterial);
		}
	}
	Slider->SetWidgetStyle(Style);
	return DynamicMaterial;
}

void USharedSlider::SynchronizeBoundWidgets()
{
	const float ResolvedMinValue = FMath::Min(MinValue, MaxValue);
	const float ResolvedMaxValue = FMath::Max(MinValue, MaxValue);
	MinValue = ResolvedMinValue;
	MaxValue = ResolvedMaxValue;
	StepSize = FMath::Max(StepSize, 0.0f);
	Value = ClampToRange(Value);

	TGuardValue<bool> SynchronizationGuard(bSynchronizingWidgets, true);

	if (Slider)
	{
		Slider->SetMinValue(MinValue);
		Slider->SetMaxValue(MaxValue);
		Slider->SetStepSize(StepSize);
		Slider->SetValue(Value);
	}

	if (ValueTextBox)
	{
		ValueTextBox->SetIsReadOnly(!bTextBoxEditable);
	}

	RefreshValueText();
}

void USharedSlider::RefreshValueText()
{
	if (!ValueTextBox)
	{
		return;
	}

	const int32 ResolvedMaximumFractionalDigits = FMath::Clamp(MaximumFractionalDigits, 0, 20);
	const int32 ResolvedMinimumFractionalDigits = FMath::Clamp(MinimumFractionalDigits, 0, ResolvedMaximumFractionalDigits);

	FNumberFormattingOptions FormattingOptions;
	FormattingOptions.SetUseGrouping(false);
	FormattingOptions.SetMinimumFractionalDigits(ResolvedMinimumFractionalDigits);
	FormattingOptions.SetMaximumFractionalDigits(ResolvedMaximumFractionalDigits);

	ValueTextBox->SetText(FText::AsNumber(Value, &FormattingOptions));
}

bool USharedSlider::TryParseValue(const FText& InText, float& OutValue) const
{
	// The whole string must parse, so "1e3" or "12abc" is rejected rather than reduced to some of its digits.
	// Both passes accept the locale's own digit characters as well as 0-9.
	FString InputString = InText.ToString();
	InputString.TrimStartAndEndInline();
	if (InputString.IsEmpty())
	{
		return false;
	}

	const FNumberParsingOptions& ParsingOptions = FNumberParsingOptions::DefaultNoGrouping();
	const int32 InputLength = InputString.Len();

	float LocalizedValue = 0.0f;
	int32 LocalizedParsedLength = 0;
	FastDecimalFormat::StringToNumber(
		*InputString,
		InputLength,
		FInternationalization::Get()
			.GetCurrentLocale()
			->GetDecimalNumberFormattingRules(),
		ParsingOptions,
		LocalizedValue,
		&LocalizedParsedLength);

	float CultureAgnosticValue = 0.0f;
	int32 CultureAgnosticParsedLength = 0;
	FastDecimalFormat::StringToNumber(
		*InputString,
		InputLength,
		FastDecimalFormat::GetCultureAgnosticFormattingRules(),
		ParsingOptions,
		CultureAgnosticValue,
		&CultureAgnosticParsedLength);

	if (LocalizedParsedLength == InputLength)
	{
		OutValue = LocalizedValue;
		return true;
	}

	if (CultureAgnosticParsedLength == InputLength)
	{
		OutValue = CultureAgnosticValue;
		return true;
	}

	return false;
}

float USharedSlider::ClampToRange(const float InValue) const
{
	const float ResolvedMinValue = FMath::Min(MinValue, MaxValue);
	const float ResolvedMaxValue = FMath::Max(MinValue, MaxValue);
	return FMath::Clamp(InValue, ResolvedMinValue, ResolvedMaxValue);
}

void USharedSlider::NotifyValueChanged()
{
	HandleValueChanged(Value);
	OnValueChanged.Broadcast(Value);
}

void USharedSlider::NotifyValueCommitted()
{
	HandleValueCommitted(Value);
	OnValueCommitted.Broadcast(Value);
}

void USharedSlider::HandleSliderValueChanged(const float InValue)
{
	if (bSynchronizingWidgets)
	{
		return;
	}

	const float NewValue = ClampToRange(InValue);
	if (Value == NewValue)
	{
		RefreshValueText();
		return;
	}

	Value = NewValue;
	RefreshValueText();

	// A mouse drag commits on release; keyboard, gamepad and stick changes are complete as they happen.
	if (bMouseCaptured)
	{
		bPlayerChangedDuringDrag = true;
	}

	NotifyValueChanged();
	if (!bMouseCaptured)
	{
		NotifyValueCommitted();
	}
}

void USharedSlider::HandleSliderMouseCaptureBegin()
{
	bMouseCaptured = true;
	bPlayerChangedDuringDrag = false;
	UpdateAppearance(true);
}

void USharedSlider::HandleSliderMouseCaptureEnd()
{
	// Only a player change commits: a silent SetValue during the drag is not one, even if it moved the value.
	bMouseCaptured = false;
	const bool bCommit = bPlayerChangedDuringDrag;
	bPlayerChangedDuringDrag = false;

	if (bCommit)
	{
		NotifyValueCommitted();
	}
	UpdateAppearance(true);
}

void USharedSlider::HandleSliderControllerCaptureBegin()
{
	bControllerCaptured = true;
	UpdateAppearance(true);
}

void USharedSlider::HandleSliderControllerCaptureEnd()
{
	bControllerCaptured = false;
	UpdateAppearance(true);
}

void USharedSlider::HandleValueTextCommitted(const FText& InText, ETextCommit::Type CommitMethod)
{
	static_cast<void>(CommitMethod);

	if (bSynchronizingWidgets || !bTextBoxEditable)
	{
		RefreshValueText();
		return;
	}

	// Typed text is validated as a whole when committed. Anything that is not a complete number is rejected and the
	// current value shown again, rather than stripped down to some other number.
	float ParsedValue = 0.0f;
	if (!TryParseValue(InText, ParsedValue) || !FMath::IsFinite(ParsedValue))
	{
		RefreshValueText();
		return;
	}

	// Typed by the player: broadcast, unlike SetValue from code.
	const float PreviousValue = Value;
	SetValue(ParsedValue);
	if (Value != PreviousValue)
	{
		NotifyValueChanged();
		NotifyValueCommitted();
	}
}
