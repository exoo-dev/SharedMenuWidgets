// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "SharedTabList.generated.h"

class USharedButton;
class UPanelWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSharedTabSelectionChanged, int32, SelectedIndex, FText, SelectedLabel);

/** Menu tab container that generates one mutually exclusive tab button per configured label across horizontal or vertical layouts. */
UCLASS(PrioritizeCategories = "Shared Tab List")
class SHAREDMENUWIDGETS_API USharedTabList : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Replaces the labels, rebuilds the generated buttons and restores a valid selection. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	void SetTabLabels(const TArray<FText>& InLabels);

	/** Recreates the button list from TabLabels. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	void RebuildTabs();

	/** Updates the inter-button spacing and rebuilds the generated list. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	void SetTabSpacing(float InSpacing);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Tab List")
	float GetTabSpacing() const { return TabSpacing; }

	/** Sets the orientation layout (Horizontal or Vertical) and rebuilds spacing margins. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	void SetOrientation(EOrientation InOrientation);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Tab List")
	EOrientation GetOrientation() const { return Orientation; }

	/** Selects one generated tab. Returns false when the index is invalid. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	bool SelectTab(int32 NewSelectedIndex);

	/** Selects another tab. Override to defer the change while confirming pending edits; true when handled or deferred. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	bool RequestTabSelection(int32 RequestedIndex);
	virtual bool RequestTabSelection_Implementation(int32 RequestedIndex);

	/** Requests the previous tab. Returns false when traversal is not possible. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	bool SelectPreviousTab();

	/** Requests the next tab. Returns false when traversal is not possible. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Tab List")
	bool SelectNextTab();

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Tab List")
	int32 GetSelectedTabIndex() const { return SelectedIndex; }

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Tab List")
	FText GetSelectedTabLabel() const;

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Tab List")
	USharedButton* GetTabAtIndex(int32 Index) const;

	/** Broadcast after the selected tab changes. Index is -1 and label empty when no tabs remain. */
	UPROPERTY(BlueprintAssignable, Category = "SharedMenuWidgets|Tab List")
	FSharedTabSelectionChanged OnTabSelectionChanged;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;

	/** Selectable button Blueprint instantiated once for every configured label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List")
	TSubclassOf<USharedButton> TabButtonClass;

	/** Ordered tabs used to construct the button list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List")
	TArray<FText> TabLabels;

	/** Initial selection used whenever the previous index cannot be restored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List", meta = (ClampMin = "0"))
	int32 DefaultSelectedIndex = 0;

	/** Inter-button space inserted between adjacent generated tabs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List", meta = (ClampMin = "0.0"))
	float TabSpacing = 0.0f;

	/** Layout direction determining whether spacing applies horizontally or vertically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List")
	TEnumAsByte<EOrientation> Orientation = Orient_Horizontal;

	/** Whether previous/next traversal cycles across the first and last tabs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab List")
	bool bWrapSelection = true;

	/** Container for generated buttons (e.g., HorizontalBox, VerticalBox, WrapBox). Its children are rebuilt by this widget. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UPanelWidget> TabsContainer;

private:
	void ClearGeneratedTabs();
	bool CanTraverse() const;
	bool TraverseSelection(int32 Delta);
	void HandleTabClicked(USharedButton* ClickedButton);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USharedButton>> GeneratedButtons;

	UPROPERTY(Transient)
	int32 SelectedIndex = INDEX_NONE;
};
