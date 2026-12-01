// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Icons/SharedIcon.h"
#include "InputCoreTypes.h"
#include "SharedMenuWidgetsSettings.h"
#include "SharedKeyIcon.generated.h"

class USharedKeyIconSet;

/**
 * Icon for one key, mouse button or gamepad button, drawn from a Shared Key Icon Set.
 * Uses the set from project settings for the key's device, unless a set is assigned directly.
 */
UCLASS(PrioritizeCategories = "Shared Key Icon",
	HideCategories = ("Shared Icon", "Shared Icon|Text", "Shared Icon|Glyph", "Shared Icon|Background"),
	meta = (DisplayName = "Shared Key Icon"))
class SHAREDMENUWIDGETS_API USharedKeyIcon : public USharedIcon
{
	GENERATED_BODY()

public:
	USharedKeyIcon(const FObjectInitializer& ObjectInitializer);

	virtual void SynchronizeProperties() override;
	virtual void BeginDestroy() override;

	/** Sets the key to display and refreshes the icon. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Key Icon")
	void SetKey(FKey InKey);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Key Icon")
	FKey GetKey() const { return Key; }

	/** Sets the icon height in Slate units; the width follows the key's background. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Key Icon")
	void SetIconHeight(float InIconHeight);

	/** Forces a key icon set instead of the project settings' set. Null returns to the project settings. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Key Icon")
	void SetKeyIconSetOverride(USharedKeyIconSet* InSet);

	/** Resolves the key again and applies it, e.g. after the key icon set's contents changed. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Key Icon")
	void RefreshKeyIcon();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	USharedKeyIconSet* GetKeyIconSet() const;
	void HandlePreferredGamepadTypeChanged(ESharedGamepadType NewGamepadType);

	FDelegateHandle PreferredGamepadTypeChangedHandle;

	/** Key, mouse button or gamepad button to display. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Key Icon", meta = (AllowPrivateAccess = true))
	FKey Key;

	/** Icon height in Slate units. The width follows the key's background, e.g. wider keycaps for Space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Key Icon", meta = (AllowPrivateAccess = true, ClampMin = "1.0"))
	float IconHeight = 32.0f;

	/** Set used instead of the project settings' set, e.g. a PlayStation-only screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Key Icon", meta = (AllowPrivateAccess = true))
	TObjectPtr<USharedKeyIconSet> KeyIconSetOverride = nullptr;

#if WITH_EDITOR
	/** Live preview: refreshes when the set in use or the project settings are edited anywhere in the editor. */
	void HandleObjectPropertyChanged(UObject* Object, struct FPropertyChangedEvent& PropertyChangedEvent);

	FDelegateHandle ObjectPropertyChangedHandle;
#endif
};
