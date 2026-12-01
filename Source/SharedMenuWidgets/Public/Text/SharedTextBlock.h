// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "Text/SharedTextStyle.h"
#include "SharedTextBlock.generated.h"

/**
 * Text widget backed by an optional Shared text style asset.
 * The style owns font and drop shadow, and color when it opts in; transform, line height and strike stay on the widget.
 */
UCLASS(BlueprintType, ClassGroup = UI, meta = (Category = "Shared Menu Widgets", DisplayName = "Shared Text Block", PrioritizeCategories = "Shared Text Block"))
class SHAREDMENUWIDGETS_API USharedTextBlock : public UTextBlock
{
	GENERATED_BODY()

public:
	USharedTextBlock();

	virtual void SynchronizeProperties() override;
	virtual void BeginDestroy() override;

	/** Sets the text style and applies it. Passing null unlocks and restores native UTextBlock appearance settings. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Text")
	void SetTextStyle(USharedTextStyle* InTextStyle);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Text")
	USharedTextStyle* GetTextStyle() const { return TextStyle; }

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
	virtual bool CanEditChange(const FProperty* InProperty) const override;
#endif

protected:
	virtual void OnTextChanged() override;

private:
	void ApplyTextStyle();
	void RefreshAutoCollapse();

	/** References the text style asset to use. Null means native UTextBlock appearance settings apply instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Text Block", meta = (ExposeOnSpawn = true, AllowPrivateAccess = true))
	TObjectPtr<USharedTextStyle> TextStyle = nullptr;

	/**
	 * True to collapse this widget while its text is empty, and make it
	 * SelfHitTestInvisible while non-empty. When enabled, this owns the
	 * widget's Visibility.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Text Block", meta = (AllowPrivateAccess = true))
	bool bAutoCollapseWithEmptyText = false;

#if WITH_EDITOR
	/** Live refresh: resync when the assigned style asset is edited anywhere in the editor. */
	void HandleObjectPropertyChanged(UObject* Object, struct FPropertyChangedEvent& PropertyChangedEvent);

	FDelegateHandle ObjectPropertyChangedHandle;
#endif
};
