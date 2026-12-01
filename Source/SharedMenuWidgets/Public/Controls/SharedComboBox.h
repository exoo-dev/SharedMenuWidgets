// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ComboBoxString.h"
#include "Types/SlateEnums.h"
#include "SharedComboBox.generated.h"

class FActiveTimerHandle;
class SSharedComboBoxWrapper;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedComboBoxEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSharedComboBoxInteractionStateChanged, bool, bHovered, bool, bFocused);

/**
 * String combo box that reports hover, focus and menu closing, which the native combo box does not expose.
 * Options, selection, styles and native events remain inherited UComboBoxString properties.
 */
UCLASS(meta = (Category = "Shared Menu Widgets", DisplayName = "Shared Combo Box"))
class SHAREDMENUWIDGETS_API USharedComboBox : public UComboBoxString
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	/**
	 * Hover or focus changed. Hovered: the pointer is over the combo box, not its open list.
	 * Focused: the combo box is in the focus path or its list is open, as opening moves focus into the list.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Shared Combo Box|Events")
	FSharedComboBoxInteractionStateChanged OnInteractionStateChanged;

	/** The option list closed, whether by selection, cancel or clicking elsewhere. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Combo Box|Events")
	FSharedComboBoxEvent OnMenuClosed;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandleOpening() override;

private:
	void HandleHoverChanged(bool bInHovered);
	void HandleFocusPathChanged(bool bInFocusPath);
	EActiveTimerReturnType HandleMenuOpenTimer(double InCurrentTime, float InDeltaTime);
	void UpdateInteractionState();

	TSharedPtr<SSharedComboBoxWrapper> MyWrapper;
	TSharedPtr<FActiveTimerHandle> MenuOpenTimer;

	bool bIsPointerOver = false;
	bool bIsInFocusPath = false;
	bool bIsMenuOpen = false;
	bool bReportedHovered = false;
	bool bReportedFocused = false;
};
