// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedComboBox.h"

#include "Slate/SSharedComboBoxWrapper.h"
#include "Types/WidgetActiveTimerDelegate.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedComboBox)

#define LOCTEXT_NAMESPACE "SharedComboBox"

TSharedRef<SWidget> USharedComboBox::RebuildWidget()
{
	// Built first, as the wrapper needs MyComboBox to close its list.
	const TSharedRef<SWidget> ComboBoxWidget = Super::RebuildWidget();

	// The native combo box exposes no pointer or focus hooks; the wrapper sits on the same hover and focus paths.
	MyWrapper = SNew(SSharedComboBoxWrapper)
		.MenuAnchor(MyComboBox)
		.OnHoverChanged(BIND_UOBJECT_DELEGATE(FSharedComboBoxStateChanged, HandleHoverChanged))
		.OnFocusPathChanged(BIND_UOBJECT_DELEGATE(FSharedComboBoxStateChanged, HandleFocusPathChanged))
		[
			ComboBoxWidget
		];

	return MyWrapper.ToSharedRef();
}

void USharedComboBox::ReleaseSlateResources(const bool bReleaseChildren)
{
	if (MyWrapper.IsValid() && MenuOpenTimer.IsValid())
	{
		MyWrapper->UnRegisterActiveTimer(MenuOpenTimer.ToSharedRef());
	}

	MenuOpenTimer.Reset();
	MyWrapper.Reset();

	// The Slate widget is gone, so its states end silently, as on destruction.
	bIsPointerOver = false;
	bIsInFocusPath = false;
	bIsMenuOpen = false;
	bReportedHovered = false;
	bReportedFocused = false;

	Super::ReleaseSlateResources(bReleaseChildren);
}

void USharedComboBox::HandleOpening()
{
	Super::HandleOpening();

	if (bIsMenuOpen || !MyWrapper.IsValid())
	{
		return;
	}

	bIsMenuOpen = true;
	UpdateInteractionState();

	// SComboBox reports closing only to itself, so watch the open state while the list is shown.
	MenuOpenTimer = MyWrapper->RegisterActiveTimer(0.0f, FWidgetActiveTimerDelegate::CreateUObject(this, &ThisClass::HandleMenuOpenTimer));
}

EActiveTimerReturnType USharedComboBox::HandleMenuOpenTimer(double InCurrentTime, float InDeltaTime)
{
	if (IsOpen())
	{
		return EActiveTimerReturnType::Continue;
	}

	MenuOpenTimer.Reset();
	bIsMenuOpen = false;
	OnMenuClosed.Broadcast();
	UpdateInteractionState();
	return EActiveTimerReturnType::Stop;
}

void USharedComboBox::HandleHoverChanged(const bool bInHovered)
{
	bIsPointerOver = bInHovered;
	UpdateInteractionState();
}

void USharedComboBox::HandleFocusPathChanged(const bool bInFocusPath)
{
	bIsInFocusPath = bInFocusPath;
	UpdateInteractionState();
}

void USharedComboBox::UpdateInteractionState()
{
	// An open list holds focus inside its popup, which is still this combo box to the player.
	const bool bFocused = bIsInFocusPath || bIsMenuOpen;
	if (bReportedHovered == bIsPointerOver && bReportedFocused == bFocused)
	{
		return;
	}

	bReportedHovered = bIsPointerOver;
	bReportedFocused = bFocused;
	OnInteractionStateChanged.Broadcast(bReportedHovered, bReportedFocused);
}

#if WITH_EDITOR

const FText USharedComboBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
