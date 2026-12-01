// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedTabList.h"

#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelSlot.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBoxSlot.h"
#include "Buttons/SharedButton.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedTabList)

void USharedTabList::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	RebuildTabs();
}

void USharedTabList::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		RebuildTabs();
	}
}

void USharedTabList::SetTabLabels(const TArray<FText>& InLabels)
{
	TabLabels = InLabels;
	RebuildTabs();
}

void USharedTabList::SetTabSpacing(const float InSpacing)
{
	const float ClampedSpacing = FMath::Max(InSpacing, 0.0f);
	if (!FMath::IsNearlyEqual(TabSpacing, ClampedSpacing))
	{
		TabSpacing = ClampedSpacing;
		RebuildTabs();
	}
}

void USharedTabList::SetOrientation(const EOrientation InOrientation)
{
	if (Orientation != InOrientation)
	{
		Orientation = InOrientation;
		RebuildTabs();
	}
}

void USharedTabList::RebuildTabs()
{
	if (!TabsContainer)
	{
		return;
	}

	const int32 PreviousSelectedIndex = SelectedIndex;
	ClearGeneratedTabs();

	if (!TabButtonClass)
	{
		return;
	}

	for (int32 Index = 0; Index < TabLabels.Num(); ++Index)
	{
		USharedButton* NewButton = CreateWidget<USharedButton>(this, TabButtonClass);
		if (!IsValid(NewButton))
		{
			ClearGeneratedTabs();
			return;
		}

		NewButton->SetIsFocusable(false);
		NewButton->SetInternalButtonFocusable(false);
		NewButton->SetButtonLabel(TabLabels[Index]);
		NewButton->NativeOnClicked.AddUObject(this, &ThisClass::HandleTabClicked);

		UPanelSlot* GenericSlot = TabsContainer->AddChild(NewButton);
		if (!GenericSlot)
		{
			NewButton->NativeOnClicked.RemoveAll(this);
			ClearGeneratedTabs();
			return;
		}

		// Apply spacing based on orientation and slot type
		if (Index > 0 && TabSpacing > 0.0f)
		{
			if (Orientation == Orient_Horizontal)
			{
				if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(GenericSlot))
				{
					HorizontalSlot->SetPadding(FMargin(TabSpacing, 0.0f, 0.0f, 0.0f));
				}
			}
			else if (Orientation == Orient_Vertical)
			{
				if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(GenericSlot))
				{
					VerticalSlot->SetPadding(FMargin(0.0f, TabSpacing, 0.0f, 0.0f));
				}
			}
		}

		GeneratedButtons.Add(NewButton);
	}

	if (GeneratedButtons.IsEmpty())
	{
		if (PreviousSelectedIndex != INDEX_NONE && !IsDesignTime())
		{
			OnTabSelectionChanged.Broadcast(INDEX_NONE, FText::GetEmpty());
		}
		return;
	}

	const int32 IndexToSelect = GeneratedButtons.IsValidIndex(PreviousSelectedIndex)
		? PreviousSelectedIndex
		: (GeneratedButtons.IsValidIndex(DefaultSelectedIndex) ? DefaultSelectedIndex : 0);

	SelectedIndex = PreviousSelectedIndex;
	SelectTab(IndexToSelect);
}

bool USharedTabList::SelectTab(const int32 NewSelectedIndex)
{
	if (!GeneratedButtons.IsValidIndex(NewSelectedIndex))
	{
		return false;
	}

	const bool bSelectionChanged = (SelectedIndex != NewSelectedIndex);
	SelectedIndex = NewSelectedIndex;

	for (int32 Index = 0; Index < GeneratedButtons.Num(); ++Index)
	{
		if (USharedButton* Button = GeneratedButtons[Index])
		{
			Button->SetSelected(Index == SelectedIndex);
		}
	}

	if (bSelectionChanged && !IsDesignTime())
	{
		OnTabSelectionChanged.Broadcast(SelectedIndex, GetSelectedTabLabel());
	}

	return true;
}

bool USharedTabList::RequestTabSelection_Implementation(const int32 RequestedIndex)
{
	return SelectTab(RequestedIndex);
}

bool USharedTabList::CanTraverse() const
{
	return GetIsEnabled() && IsVisible() && GeneratedButtons.Num() > 1;
}

bool USharedTabList::SelectPreviousTab()
{
	return TraverseSelection(-1);
}

bool USharedTabList::SelectNextTab()
{
	return TraverseSelection(1);
}

bool USharedTabList::TraverseSelection(const int32 Delta)
{
	if (!CanTraverse())
	{
		return false;
	}

	const int32 Count = GeneratedButtons.Num();
	if (!GeneratedButtons.IsValidIndex(SelectedIndex))
	{
		return RequestTabSelection(0);
	}

	int32 TargetIndex = SelectedIndex + Delta;

	if (bWrapSelection)
	{
		TargetIndex = (TargetIndex % Count + Count) % Count;
	}
	else if (!GeneratedButtons.IsValidIndex(TargetIndex))
	{
		return false;
	}

	return RequestTabSelection(TargetIndex);
}

FText USharedTabList::GetSelectedTabLabel() const
{
	return TabLabels.IsValidIndex(SelectedIndex) ? TabLabels[SelectedIndex] : FText::GetEmpty();
}

USharedButton* USharedTabList::GetTabAtIndex(const int32 Index) const
{
	return GeneratedButtons.IsValidIndex(Index) ? GeneratedButtons[Index] : nullptr;
}

void USharedTabList::ClearGeneratedTabs()
{
	for (USharedButton* Button : GeneratedButtons)
	{
		if (IsValid(Button))
		{
			Button->NativeOnClicked.RemoveAll(this);
		}
	}

	GeneratedButtons.Reset();
	SelectedIndex = INDEX_NONE;

	if (TabsContainer)
	{
		TabsContainer->ClearChildren();
	}
}

void USharedTabList::HandleTabClicked(USharedButton* ClickedButton)
{
	const int32 ClickedIndex = GeneratedButtons.IndexOfByPredicate(
		[ClickedButton](const TObjectPtr<USharedButton>& Candidate)
		{
			return Candidate.Get() == ClickedButton;
		});

	if (GeneratedButtons.IsValidIndex(ClickedIndex))
	{
		RequestTabSelection(ClickedIndex);
	}
}
