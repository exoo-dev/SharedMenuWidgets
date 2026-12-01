// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SharedOptionSelector.generated.h"

class UButton;
class USharedTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSharedOptionSelectorSelectionChanged, int32, SelectedIndex, FText, SelectedOption);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSharedOptionSelectorInteractionStateChanged, bool, bHovered, bool, bFocused);

/**
 * Composite that cycles through discrete text options. Focusable itself, so it receives Left/Right
 * navigation directly; its arrow buttons are not, so they never steal that focus.
 * Decoration (background, arrows, indicators) belongs to the Blueprint, driven by the appearance and options events.
 * Requires: TextValue, SelectPreviousBtn, SelectNextBtn.
 */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Option Selector")
class SHAREDMENUWIDGETS_API USharedOptionSelector : public UUserWidget
{
	GENERATED_BODY()

public:
	USharedOptionSelector(const FObjectInitializer& ObjectInitializer);

	virtual void SetIsEnabled(bool bInIsEnabled) override;

	/** Replaces the available options and preserves the selected index when possible. Does not broadcast OnSelectionChanged. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	void SetOptions(const TArray<FText>& InOptions);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	TArray<FText> GetOptions() const { return Options; }

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	int32 GetOptionCount() const { return Options.Num(); }

	/** Appends an option. Selects it when it is the first one. Does not broadcast OnSelectionChanged. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	void AddOption(const FText& Option);

	/**
	 * Removes the first option matching this text. A removed selection moves to the option that took its place,
	 * or the new last one. Returns false when no option matches. Does not broadcast OnSelectionChanged.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	bool RemoveOption(const FText& Option);

	/** Removes every option, leaving no selection. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	void ClearOptions();

	/** Index of the first option matching this text, or INDEX_NONE. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	int32 FindOptionIndex(const FText& Option) const;

	/** Empty when the index is out of range. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	FText GetOptionAtIndex(int32 Index) const;

	/** Selects an option by index from code. Returns true only when the selection changes. Does not broadcast OnSelectionChanged. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	bool SetSelectedIndex(int32 NewSelectedIndex);

	/** Selects the first option matching this text. Returns true only when the selection changes. Does not broadcast OnSelectionChanged. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	bool SetSelectedOption(const FText& Option);

	/**
	 * Steps to the previous option as player input would, and broadcasts. Returns false at the first
	 * option when wrapping is off, and whenever there are no options.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	bool SelectPreviousOption();

	/**
	 * Steps to the next option as player input would, and broadcasts. Returns false at the last
	 * option when wrapping is off, and whenever there are no options.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	bool SelectNextOption();

	/** INDEX_NONE while there are no options. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** Empty while there are no options. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	FText GetSelectedOption() const;

	/** Whether stepping past either end cycles to the other. Refreshes arrow availability. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Option Selector")
	void SetWrapSelection(bool bInWrapSelection);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	bool GetWrapSelection() const { return bWrapSelection; }

	/** Whether stepping back would change the selection. Also drives the previous arrow's enabled state. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	bool CanSelectPrevious() const;

	/** Whether stepping forward would change the selection. Also drives the next arrow's enabled state. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Option Selector")
	bool CanSelectNext() const;

	/**
	 * Player-driven selection changes only: arrows, keys, stick, Select Previous/Next. Code setters stay silent,
	 * unlike UComboBoxString, so bound settings are not written back while they sync the selector.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Shared Option Selector|Events")
	FSharedOptionSelectorSelectionChanged OnSelectionChanged;

	/** Hover or focus changed. Hovered includes the arrows; Focused means the selector or a child is in the focus path. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Option Selector|Events")
	FSharedOptionSelectorInteractionStateChanged OnInteractionStateChanged;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;

	/** Initializes appearance and updates it on transitions. Enabled reports this widget's own flag. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Option Selector")
	void OnAppearanceStateChanged(bool bInHighlighted, bool bInEnabled);

	/**
	 * The displayed selection, the options or arrow availability changed, including silent code changes.
	 * Refresh selection-dependent decoration here, such as an indicator material. Index is INDEX_NONE without options.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Option Selector")
	void OnOptionsUpdated(int32 InSelectedIndex, int32 InOptionCount);

	/** Overridable counterpart of OnSelectionChanged, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Option Selector", meta = (DisplayName = "Selection Changed"))
	void HandleSelectionChanged(int32 InSelectedIndex, const FText& InSelectedOption);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetOptions, Category = "Shared Option Selector|Options", meta = (ExposeOnSpawn = true))
	TArray<FText> Options;

	/** Initial selection used when no current index can be preserved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Option Selector|Options", meta = (ClampMin = "0"))
	int32 DefaultSelectedIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetWrapSelection, Category = "Shared Option Selector|Options")
	bool bWrapSelection = true;

	/** Shows the selected option. Typography is set on this text block, for example with a text style. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedTextBlock> TextValue;

	/** Any UButton, including a Shared Shape Button. Made non-focusable; disabled when it cannot step. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UButton> SelectPreviousBtn;

	/** Any UButton, including a Shared Shape Button. Made non-focusable; disabled when it cannot step. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UButton> SelectNextBtn;

private:
	/** Changes the selection; broadcasts only when the change comes from player input. */
	bool ApplySelection(int32 NewSelectedIndex, bool bBroadcast);

	void SetBoundButtonsFocusable(bool bInFocusable);
	void ResolveInitialSelection();

	/** Pushes the label and arrow availability, then notifies the Blueprint through OnOptionsUpdated. */
	void RefreshContent();

	/** Broadcasts OnInteractionStateChanged when either value changes, then refreshes the appearance. */
	void SetInteractionState(bool bInHovered, bool bInFocused);

	void UpdateAppearance(bool bForceAppearanceUpdate);

	/** Changes the option when Slate executes horizontal navigation; no focus destination keeps focus here. */
	TSharedPtr<SWidget> HandleOptionNavigation(EUINavigation Direction);

	UFUNCTION()
	void HandlePreviousButtonClicked();

	UFUNCTION()
	void HandleNextButtonClicked();

	UPROPERTY(Transient)
	int32 SelectedIndex = INDEX_NONE;

	bool bPointerOver = false;
	bool bInFocusPath = false;
	bool bIsHighlighted = false;
	bool bLastEnabled = true;
};
