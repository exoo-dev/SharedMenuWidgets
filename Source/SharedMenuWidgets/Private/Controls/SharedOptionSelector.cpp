// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedOptionSelector.h"

#include "Components/Button.h"
#include "Input/NavigationReply.h"
#include "Text/SharedTextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedOptionSelector)

USharedOptionSelector::USharedOptionSelector(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Focusable so it receives Left/Right navigation directly; the arrow buttons stay
	// non-focusable (see SetBoundButtonsFocusable) so they don't steal navigation focus.
	SetIsFocusable(true);
}

TSharedRef<SWidget> USharedOptionSelector::RebuildWidget()
{
	// Apply after Blueprint defaults and before the child Slate buttons are built.
	SetIsFocusable(true);
	SetDesiredFocusWidget(nullptr);
	SetBoundButtonsFocusable(false);
	return Super::RebuildWidget();
}

void USharedOptionSelector::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetBoundButtonsFocusable(false);
	ResolveInitialSelection();
	RefreshContent();
}

void USharedOptionSelector::NativePreConstruct()
{
	Super::NativePreConstruct();

	SetBoundButtonsFocusable(false);
	ResolveInitialSelection();
	RefreshContent();
	UpdateAppearance(true);
}

void USharedOptionSelector::NativeConstruct()
{
	Super::NativeConstruct();

	if (SelectPreviousBtn)
	{
		SelectPreviousBtn->OnClicked.RemoveDynamic(this, &ThisClass::HandlePreviousButtonClicked);
		SelectPreviousBtn->OnClicked.AddDynamic(this, &ThisClass::HandlePreviousButtonClicked);
	}

	if (SelectNextBtn)
	{
		SelectNextBtn->OnClicked.RemoveDynamic(this, &ThisClass::HandleNextButtonClicked);
		SelectNextBtn->OnClicked.AddDynamic(this, &ThisClass::HandleNextButtonClicked);
	}

	RefreshContent();
	UpdateAppearance(true);
}

void USharedOptionSelector::NativeDestruct()
{
	if (SelectPreviousBtn)
	{
		SelectPreviousBtn->OnClicked.RemoveDynamic(this, &ThisClass::HandlePreviousButtonClicked);
	}

	if (SelectNextBtn)
	{
		SelectNextBtn->OnClicked.RemoveDynamic(this, &ThisClass::HandleNextButtonClicked);
	}

	// Transient interaction state only; the selection is kept for the next construct. Blueprint events must not run
	// during teardown, so this clears without notifying.
	bPointerOver = false;
	bInFocusPath = false;
	bIsHighlighted = false;

	Super::NativeDestruct();
}

void USharedOptionSelector::SetIsEnabled(const bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);
	UpdateAppearance(false);
}

void USharedOptionSelector::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	SetInteractionState(true, bInFocusPath);
}

void USharedOptionSelector::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	SetInteractionState(false, bInFocusPath);
}

void USharedOptionSelector::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	SetInteractionState(bPointerOver, true);
}

void USharedOptionSelector::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	SetInteractionState(bPointerOver, false);
}

void USharedOptionSelector::SetInteractionState(const bool bInHovered, const bool bInFocused)
{
	if (bPointerOver != bInHovered || bInFocusPath != bInFocused)
	{
		bPointerOver = bInHovered;
		bInFocusPath = bInFocused;
		OnInteractionStateChanged.Broadcast(bPointerOver, bInFocusPath);
	}

	UpdateAppearance(false);
}

FNavigationReply USharedOptionSelector::NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	if (GetIsEnabled() && (Direction == EUINavigation::Left || Direction == EUINavigation::Right))
	{
		// Defer the selection change until navigation executes, as navigation replies can also be queried.
		return FNavigationReply::Custom(FNavigationDelegate::CreateUObject(this, &ThisClass::HandleOptionNavigation));
	}

	return Super::NativeOnNavigation(InGeometry, InNavigationEvent, InDefaultReply);
}

TSharedPtr<SWidget> USharedOptionSelector::HandleOptionNavigation(const EUINavigation Direction)
{
	if (GetIsEnabled())
	{
		if (Direction == EUINavigation::Left)
		{
			SelectPreviousOption();
		}
		else if (Direction == EUINavigation::Right)
		{
			SelectNextOption();
		}
	}

	// No new focus target, including at non-wrapping boundaries and with zero or one option.
	return nullptr;
}

void USharedOptionSelector::SetOptions(const TArray<FText>& InOptions)
{
	Options = InOptions;
	ResolveInitialSelection();
	RefreshContent();
}

void USharedOptionSelector::AddOption(const FText& Option)
{
	Options.Add(Option);
	ResolveInitialSelection();
	RefreshContent();
}

bool USharedOptionSelector::RemoveOption(const FText& Option)
{
	const int32 RemovedIndex = FindOptionIndex(Option);
	if (RemovedIndex == INDEX_NONE)
	{
		return false;
	}

	Options.RemoveAt(RemovedIndex);

	// Keep the selected option when another one is removed; a removed selection moves to its replacement.
	if (Options.IsEmpty())
	{
		SelectedIndex = INDEX_NONE;
	}
	else if (RemovedIndex < SelectedIndex || SelectedIndex >= Options.Num())
	{
		SelectedIndex = FMath::Max(SelectedIndex - 1, 0);
	}

	RefreshContent();
	return true;
}

void USharedOptionSelector::ClearOptions()
{
	if (Options.IsEmpty())
	{
		return;
	}

	Options.Reset();
	SelectedIndex = INDEX_NONE;
	RefreshContent();
}

int32 USharedOptionSelector::FindOptionIndex(const FText& Option) const
{
	return Options.IndexOfByPredicate([&Option](const FText& Candidate)
	{
		return Candidate.EqualTo(Option);
	});
}

FText USharedOptionSelector::GetOptionAtIndex(const int32 Index) const
{
	return Options.IsValidIndex(Index)
		? Options[Index]
		: FText::GetEmpty();
}

bool USharedOptionSelector::SetSelectedIndex(const int32 NewSelectedIndex)
{
	return ApplySelection(NewSelectedIndex, false);
}

bool USharedOptionSelector::SetSelectedOption(const FText& Option)
{
	return ApplySelection(FindOptionIndex(Option), false);
}

bool USharedOptionSelector::ApplySelection(const int32 NewSelectedIndex, const bool bBroadcast)
{
	if (!Options.IsValidIndex(NewSelectedIndex) || SelectedIndex == NewSelectedIndex)
	{
		return false;
	}

	SelectedIndex = NewSelectedIndex;

	// Captured before any Blueprint event runs: OnOptionsUpdated or Selection Changed may change the selection again,
	// and the notification must still report the option the player chose, as one consistent index and label.
	const int32 ChosenIndex = SelectedIndex;
	const FText ChosenOption = GetSelectedOption();

	RefreshContent();

	if (bBroadcast)
	{
		HandleSelectionChanged(ChosenIndex, ChosenOption);
		OnSelectionChanged.Broadcast(ChosenIndex, ChosenOption);
	}
	return true;
}

bool USharedOptionSelector::SelectPreviousOption()
{
	if (Options.IsEmpty())
	{
		return false;
	}

	if (!Options.IsValidIndex(SelectedIndex))
	{
		return ApplySelection(0, true);
	}

	if (SelectedIndex > 0)
	{
		return ApplySelection(SelectedIndex - 1, true);
	}

	return bWrapSelection && Options.Num() > 1
		? ApplySelection(Options.Num() - 1, true)
		: false;
}

bool USharedOptionSelector::SelectNextOption()
{
	if (Options.IsEmpty())
	{
		return false;
	}

	if (!Options.IsValidIndex(SelectedIndex))
	{
		return ApplySelection(0, true);
	}

	if (SelectedIndex < Options.Num() - 1)
	{
		return ApplySelection(SelectedIndex + 1, true);
	}

	return bWrapSelection && Options.Num() > 1
		? ApplySelection(0, true)
		: false;
}

FText USharedOptionSelector::GetSelectedOption() const
{
	return Options.IsValidIndex(SelectedIndex)
		? Options[SelectedIndex]
		: FText::GetEmpty();
}

void USharedOptionSelector::SetWrapSelection(const bool bInWrapSelection)
{
	if (bWrapSelection == bInWrapSelection)
	{
		return;
	}

	bWrapSelection = bInWrapSelection;
	RefreshContent();
}

bool USharedOptionSelector::CanSelectPrevious() const
{
	return Options.Num() > 1 && Options.IsValidIndex(SelectedIndex) && (bWrapSelection || SelectedIndex > 0);
}

bool USharedOptionSelector::CanSelectNext() const
{
	return Options.Num() > 1 && Options.IsValidIndex(SelectedIndex) && (bWrapSelection || SelectedIndex < Options.Num() - 1);
}

void USharedOptionSelector::SetBoundButtonsFocusable(const bool bInFocusable)
{
	// UButton/SButton focusability is a construction-time property in UE 5.8.
	// InitIsFocusable is protected, so set the backing property before the
	// bound buttons build their Slate widgets.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	if (SelectPreviousBtn)
	{
		SelectPreviousBtn->IsFocusable = bInFocusable;
	}
	if (SelectNextBtn)
	{
		SelectNextBtn->IsFocusable = bInFocusable;
	}
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

void USharedOptionSelector::ResolveInitialSelection()
{
	// No options means no selection, an empty label and both arrows disabled.
	if (Options.IsEmpty())
	{
		SelectedIndex = INDEX_NONE;
		return;
	}

	if (!Options.IsValidIndex(SelectedIndex))
	{
		SelectedIndex = FMath::Clamp(DefaultSelectedIndex, 0, Options.Num() - 1);
	}
}

void USharedOptionSelector::RefreshContent()
{
	if (TextValue)
	{
		TextValue->SetText(GetSelectedOption());
	}

	if (SelectPreviousBtn)
	{
		SelectPreviousBtn->SetIsEnabled(CanSelectPrevious());
	}
	if (SelectNextBtn)
	{
		SelectNextBtn->SetIsEnabled(CanSelectNext());
	}

	OnOptionsUpdated(SelectedIndex, Options.Num());
}

void USharedOptionSelector::UpdateAppearance(const bool bForceAppearanceUpdate)
{
	const bool bEnabled = GetIsEnabled();
	const bool bShouldBeHighlighted = bEnabled && (bPointerOver || bInFocusPath);

	bool bStateChanged = bLastEnabled != bEnabled;
	bLastEnabled = bEnabled;

	if (bIsHighlighted != bShouldBeHighlighted)
	{
		bIsHighlighted = bShouldBeHighlighted;
		bStateChanged = true;
	}

	if (bStateChanged || bForceAppearanceUpdate)
	{
		OnAppearanceStateChanged(bIsHighlighted, bEnabled);
	}
}

void USharedOptionSelector::HandlePreviousButtonClicked()
{
	// Slate assigns click focus to this composite because its arrow buttons are not focusable.
	SelectPreviousOption();
}

void USharedOptionSelector::HandleNextButtonClicked()
{
	SelectNextOption();
}
