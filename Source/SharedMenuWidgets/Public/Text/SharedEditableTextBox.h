// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/EditableTextBox.h"
#include "Text/SharedTextStyle.h"
#include "SharedEditableTextBox.generated.h"

/**
 * Editable text box backed by an optional Shared text style asset.
 * The style owns the text's font only; color, shadow, backgrounds and padding stay on the widget.
 */
UCLASS(BlueprintType, ClassGroup = UI, meta = (Category = "Shared Menu Widgets", DisplayName = "Shared Editable Text Box", PrioritizeCategories = "Shared Editable Text Box"))
class SHAREDMENUWIDGETS_API USharedEditableTextBox : public UEditableTextBox
{
	GENERATED_BODY()

public:
	USharedEditableTextBox();

	virtual void SynchronizeProperties() override;
	virtual void BeginDestroy() override;

	/** Sets the text style and applies it. Passing null unlocks and restores the native text box style. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Text")
	void SetTextStyle(USharedTextStyle* InTextStyle);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Text")
	USharedTextStyle* GetTextStyle() const { return TextStyle; }

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
	virtual bool CanEditChange(const FProperty* InProperty) const override;
#endif

private:
	void ApplyTextStyle();

	/** References the text style asset to use. Null means the native text box style applies instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Editable Text Box", meta = (ExposeOnSpawn = true, AllowPrivateAccess = true))
	TObjectPtr<USharedTextStyle> TextStyle = nullptr;

#if WITH_EDITOR
	/** Live refresh: resync when the assigned style asset is edited anywhere in the editor. */
	void HandleObjectPropertyChanged(UObject* Object, struct FPropertyChangedEvent& PropertyChangedEvent);

	FDelegateHandle ObjectPropertyChangedHandle;
#endif
};
