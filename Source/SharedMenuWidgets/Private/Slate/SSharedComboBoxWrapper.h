// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FSharedComboBoxStateChanged, bool);

class SMenuAnchor;

/** Invisible wrapper that reports when its content is hovered or enters and leaves the focus path. */
class SSharedComboBoxWrapper final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSharedComboBoxWrapper) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		/** Combo box whose open list Back closes. */
		SLATE_ARGUMENT(TSharedPtr<SMenuAnchor>, MenuAnchor)
		SLATE_EVENT(FSharedComboBoxStateChanged, OnHoverChanged)
		SLATE_EVENT(FSharedComboBoxStateChanged, OnFocusPathChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;

	/** UMG focuses the wrapper, as it is the UWidget's root; it accepts focus only when the combo box does and passes it on. */
	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;

	/**
	 * SComboBox closes its list on Back but leaves the key unhandled, so the menu would close too; close it here first.
	 * Accept on the inner button is routed to the combo box so a gamepad open and commit always take two presses.
	 */
	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TWeakPtr<SMenuAnchor> MenuAnchor;
	FSharedComboBoxStateChanged OnHoverChanged;
	FSharedComboBoxStateChanged OnFocusPathChanged;
	bool bIsInFocusPath = false;
};
