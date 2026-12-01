// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SharedToggleButtons.generated.h"

class USharedButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedToggleButtonsSelectionChanged, int32, SelectedIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedToggleButtonsHighlightChanged, bool, bIsHighlighted);

/**
 * Segmented control built from two mutually-exclusive selectable buttons.
 * This widget is the focusable navigation unit; its children are not, so Left/Right selects between them.
 * Requires: FirstButton, SecondButton.
 */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Toggle Buttons")
class SHAREDMENUWIDGETS_API USharedToggleButtons : public UUserWidget
{
	GENERATED_BODY()

public:
	USharedToggleButtons(const FObjectInitializer& ObjectInitializer);

	virtual void SetIsEnabled(bool bInIsEnabled) override;

	/** Selects a button by index from code (0 = first, 1 = second). Clamped. Does not broadcast OnSelectionChanged. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Toggle Buttons")
	void SetSelectedIndex(int32 InIndex);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Toggle Buttons")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** Selects the first button as player input would, and broadcasts. Clamped, not wrapped. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Toggle Buttons")
	void SelectPrevious();

	/** Selects the second button as player input would, and broadcasts. Clamped, not wrapped. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Toggle Buttons")
	void SelectNext();

	/** Updates the first button's label. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Toggle Buttons")
	void SetFirstButtonText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Toggle Buttons")
	FText GetFirstButtonText() const { return FirstButtonText; }

	/** Updates the second button's label. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Toggle Buttons")
	void SetSecondButtonText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Toggle Buttons")
	FText GetSecondButtonText() const { return SecondButtonText; }

	/** True while the widget is hovered or in the focus path, and enabled. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Toggle Buttons")
	bool IsHighlighted() const { return bIsHighlighted; }

	/** Player-driven changes only: clicks, keys, stick, Select Previous/Next. SetSelectedIndex stays silent. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Toggle Buttons|Events")
	FSharedToggleButtonsSelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shared Toggle Buttons|Events")
	FSharedToggleButtonsHighlightChanged OnHighlightChanged;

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
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Toggle Buttons")
	void OnAppearanceStateChanged(bool bInHighlighted, bool bInEnabled);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetFirstButtonText, Category = "Shared Toggle Buttons", DisplayName = "First Button Text")
	FText FirstButtonText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetSecondButtonText, Category = "Shared Toggle Buttons", DisplayName = "Second Button Text")
	FText SecondButtonText;

	/** Selection applied once when the widget is created, and shown in the designer preview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Toggle Buttons", meta = (ClampMin = "0", ClampMax = "1"))
	int32 DefaultSelectedIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedButton> FirstButton;

	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedButton> SecondButton;

private:
	/** Changes the selection; broadcasts only when the change comes from player input. */
	void ApplySelection(int32 InIndex, bool bBroadcast);

	/** Pushes the labels and non-focusability to both child buttons; their Blueprints own appearance. */
	void RefreshContent();

	/** Keeps focus on the composite rather than either child wrapper or its interaction surface. */
	void ConfigureFocus();

	/** Applies the current selection to the two buttons' selected state. */
	void RefreshSelectionVisuals();

	void UpdateAppearance(bool bForceAppearanceUpdate);

	/** Changes the selection when Slate executes horizontal navigation; no focus destination keeps focus here. */
	TSharedPtr<SWidget> HandleToggleNavigation(EUINavigation Direction);

	UFUNCTION()
	void HandleFirstButtonClicked();

	UFUNCTION()
	void HandleSecondButtonClicked();

	UPROPERTY(Transient)
	int32 SelectedIndex = 0;

	bool bPointerOver = false;
	bool bInFocusPath = false;
	bool bIsHighlighted = false;
	bool bLastEnabled = true;
};
