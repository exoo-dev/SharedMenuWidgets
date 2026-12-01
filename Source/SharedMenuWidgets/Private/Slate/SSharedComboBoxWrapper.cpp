// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Slate/SSharedComboBoxWrapper.h"

#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Input/SMenuAnchor.h"

void SSharedComboBoxWrapper::Construct(const FArguments& InArgs)
{
	MenuAnchor = InArgs._MenuAnchor;
	OnHoverChanged = InArgs._OnHoverChanged;
	OnFocusPathChanged = InArgs._OnFocusPathChanged;

	ChildSlot
	[
		InArgs._Content.Widget
	];
}

void SSharedComboBoxWrapper::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnHoverChanged.ExecuteIfBound(true);
}

void SSharedComboBoxWrapper::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnHoverChanged.ExecuteIfBound(false);
}

void SSharedComboBoxWrapper::OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);

	// Slate notifies every widget in both the old and the new path, so only report actual transitions.
	const bool bNowInFocusPath = NewWidgetPath.ContainsWidget(this);
	if (bIsInFocusPath != bNowInFocusPath)
	{
		bIsInFocusPath = bNowInFocusPath;
		OnFocusPathChanged.ExecuteIfBound(bIsInFocusPath);
	}
}

bool SSharedComboBoxWrapper::SupportsKeyboardFocus() const
{
	return ChildSlot.GetWidget()->SupportsKeyboardFocus();
}

FReply SSharedComboBoxWrapper::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{	return FReply::Handled().SetUserFocus(ChildSlot.GetWidget(), InFocusEvent.GetCause());
}

FReply SSharedComboBoxWrapper::OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const TSharedPtr<SMenuAnchor> Anchor = MenuAnchor.Pin();
	if (Anchor.IsValid()
		&& Anchor->IsOpen()
		&& FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Back)
	{
		// Closing reverts the list to the committed selection and returns focus to the combo box.
		Anchor->SetIsOpen(false);
		return FReply::Handled();
	}

	if (Anchor.IsValid()
		&& !Anchor->IsOpen()
		&& FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept)
	{
		// Navigation can focus the combo box's inner button, which opens the list without the combo box's gamepad
		// state, so the next Accept closes it unselected. Opening through the combo box keeps that Accept a commit.
		const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetUserFocusedWidget(InKeyEvent.GetUserIndex());
		if (Focused.IsValid() && Focused != Anchor)
		{
			return StaticCastSharedPtr<SWidget>(Anchor)->OnKeyDown(MyGeometry, InKeyEvent);
		}
	}

	return SCompoundWidget::OnPreviewKeyDown(MyGeometry, InKeyEvent);
}
