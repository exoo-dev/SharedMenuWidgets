// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedToggleButtons.h"

#include "Buttons/SharedButton.h"
#include "Input/NavigationReply.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedToggleButtons)

USharedToggleButtons::USharedToggleButtons(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Focusable wrapper; the child buttons are made non-focusable in RefreshContent.
	SetIsFocusable(true);
}

TSharedRef<SWidget> USharedToggleButtons::RebuildWidget()
{
	// Apply after Blueprint defaults and before the child Slate buttons are built.
	ConfigureFocus();
	return Super::RebuildWidget();
}

void USharedToggleButtons::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	RefreshContent();

	// Once, at creation: a value bound before construct, or kept across a re-construct, must not be reset.
	SelectedIndex = FMath::Clamp(DefaultSelectedIndex, 0, 1);
	RefreshSelectionVisuals();
}

void USharedToggleButtons::NativePreConstruct()
{
	Super::NativePreConstruct();
	RefreshContent();

	// The designer preview follows the default; at runtime the selection already set is kept.
	if (IsDesignTime())
	{
		SelectedIndex = FMath::Clamp(DefaultSelectedIndex, 0, 1);
	}
	RefreshSelectionVisuals();
	UpdateAppearance(true);
}

void USharedToggleButtons::NativeConstruct()
{
	Super::NativeConstruct();

	if (FirstButton)
	{
		FirstButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleFirstButtonClicked);
		FirstButton->OnClicked.AddDynamic(this, &ThisClass::HandleFirstButtonClicked);
	}
	if (SecondButton)
	{
		SecondButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleSecondButtonClicked);
		SecondButton->OnClicked.AddDynamic(this, &ThisClass::HandleSecondButtonClicked);
	}

	RefreshSelectionVisuals();
	UpdateAppearance(true);
}

void USharedToggleButtons::NativeDestruct()
{
	if (FirstButton)
	{
		FirstButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleFirstButtonClicked);
	}
	if (SecondButton)
	{
		SecondButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleSecondButtonClicked);
	}

	// Transient interaction state only; the selection is kept for the next construct. Blueprint events must not run
	// during teardown, so this clears without notifying.
	bPointerOver = false;
	bInFocusPath = false;
	bIsHighlighted = false;

	Super::NativeDestruct();
}

void USharedToggleButtons::SetIsEnabled(const bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);
	UpdateAppearance(false);
}

void USharedToggleButtons::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	bPointerOver = true;
	UpdateAppearance(false);
}

void USharedToggleButtons::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	bPointerOver = false;
	UpdateAppearance(false);
}

void USharedToggleButtons::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	bInFocusPath = true;
	UpdateAppearance(false);
}

void USharedToggleButtons::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bInFocusPath = false;
	UpdateAppearance(false);
}

FNavigationReply USharedToggleButtons::NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	if (GetIsEnabled() && (Direction == EUINavigation::Left || Direction == EUINavigation::Right))
	{
		// Defer the selection change until navigation executes, as navigation replies can also be queried.
		return FNavigationReply::Custom(FNavigationDelegate::CreateUObject(this, &ThisClass::HandleToggleNavigation));
	}

	return Super::NativeOnNavigation(InGeometry, InNavigationEvent, InDefaultReply);
}

TSharedPtr<SWidget> USharedToggleButtons::HandleToggleNavigation(const EUINavigation Direction)
{
	if (GetIsEnabled())
	{
		if (Direction == EUINavigation::Left)
		{
			SelectPrevious();
		}
		else if (Direction == EUINavigation::Right)
		{
			SelectNext();
		}
	}

	// No new focus target, including when the selection is already at that end.
	return nullptr;
}

void USharedToggleButtons::SetSelectedIndex(const int32 InIndex)
{
	ApplySelection(InIndex, false);
}

void USharedToggleButtons::ApplySelection(const int32 InIndex, const bool bBroadcast)
{
	const int32 NewIndex = FMath::Clamp(InIndex, 0, 1);
	if (NewIndex == SelectedIndex)
	{
		// Still ensure visuals match (e.g. first application).
		RefreshSelectionVisuals();
		return;
	}

	SelectedIndex = NewIndex;

	// Captured before the children's selection events run Blueprint code that may change the selection again.
	const int32 ChosenIndex = SelectedIndex;
	RefreshSelectionVisuals();

	if (bBroadcast)
	{
		OnSelectionChanged.Broadcast(ChosenIndex);
	}
}

void USharedToggleButtons::SelectPrevious()
{
	ApplySelection(SelectedIndex - 1, true);
}

void USharedToggleButtons::SelectNext()
{
	ApplySelection(SelectedIndex + 1, true);
}

void USharedToggleButtons::SetFirstButtonText(const FText& InText)
{
	FirstButtonText = InText;
	RefreshContent();
}

void USharedToggleButtons::SetSecondButtonText(const FText& InText)
{
	SecondButtonText = InText;
	RefreshContent();
}

void USharedToggleButtons::RefreshContent()
{
	ConfigureFocus();

	if (FirstButton)
	{
		FirstButton->SetButtonLabel(FirstButtonText);
	}
	if (SecondButton)
	{
		SecondButton->SetButtonLabel(SecondButtonText);
	}
}

void USharedToggleButtons::ConfigureFocus()
{
	SetIsFocusable(true);
	SetDesiredFocusWidget(nullptr);

	if (FirstButton)
	{
		FirstButton->SetIsFocusable(false);
		FirstButton->SetInternalButtonFocusable(false);
	}
	if (SecondButton)
	{
		SecondButton->SetIsFocusable(false);
		SecondButton->SetInternalButtonFocusable(false);
	}
}

void USharedToggleButtons::RefreshSelectionVisuals()
{
	if (FirstButton)
	{
		FirstButton->SetSelected(SelectedIndex == 0);
	}
	if (SecondButton)
	{
		SecondButton->SetSelected(SelectedIndex == 1);
	}
}

void USharedToggleButtons::UpdateAppearance(const bool bForceAppearanceUpdate)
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
		OnAppearanceStateChanged(bIsHighlighted, bEnabled);
	}
}

void USharedToggleButtons::HandleFirstButtonClicked()
{
	// Slate assigns click focus to this composite because both child buttons are non-focusable.
	ApplySelection(0, true);
}

void USharedToggleButtons::HandleSecondButtonClicked()
{
	ApplySelection(1, true);
}
