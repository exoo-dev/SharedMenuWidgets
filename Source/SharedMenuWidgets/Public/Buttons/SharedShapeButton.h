// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "SharedShapeButton.generated.h"

class SSharedShapeButton;
class UTexture2D;
#if WITH_EDITOR
struct FAssetCompileData;
#endif

/**
 * Button whose pointer interaction is limited to the interactive part of a hit-mask texture, mapped across the button.
 * Use it as the Button inside a Shared Button to give it a custom shape. Keyboard and gamepad input is unaffected.
 *
 * Transparent areas stop this button from reacting, but do not pass input to overlapping widgets underneath:
 * Slate hit-tests by rectangle, so overlapping shaped buttons are not supported.
 */
UCLASS(meta = (DisplayName = "Shared Shape Button"))
class SHAREDMENUWIDGETS_API USharedShapeButton : public UButton
{
	GENERATED_BODY()

public:
	USharedShapeButton(const FObjectInitializer& ObjectInitializer);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	virtual void BeginDestroy() override;

	/** Sets the hit mask. Null restores rectangular interaction. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Button")
	void SetHitMaskTexture(UTexture2D* InHitMaskTexture);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	UTexture2D* GetHitMaskTexture() const { return HitMaskTexture; }

	/** Sets the value above which the mask is interactive, from 0 to 1. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Button")
	void SetHitMaskThreshold(float InHitMaskThreshold);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	float GetHitMaskThreshold() const { return HitMaskThreshold; }

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyHitMask();

	/**
	 * Shape of the interactive area, stretched across the button. Independent of the button's visuals.
	 * Use a dedicated 64x64 or 128x128 mask with Availability = CPU, separate from GPU visual textures.
	 * Alpha is used when the format has it, otherwise the single channel. A missing CPU copy uses rectangular interaction.
	 * Loaded masks retain the texture's CPU image plus one byte per pixel shared across buttons.
	 * Null keeps the normal rectangular area.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetHitMaskTexture, Category = "Hit Mask", meta = (AllowPrivateAccess = true))
	TObjectPtr<UTexture2D> HitMaskTexture = nullptr;

	/** The mask is interactive where its value is greater than this, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetHitMaskThreshold, Category = "Hit Mask", meta = (AllowPrivateAccess = true, ClampMin = "0.0", ClampMax = "1.0"))
	float HitMaskThreshold = 0.5f;

	TSharedPtr<SSharedShapeButton> MyShapeButton;

#if WITH_EDITOR
	/** Rebuilds the mask when its texture is edited or reimported in the editor. */
	void HandleObjectPropertyChanged(UObject* Object, struct FPropertyChangedEvent& PropertyChangedEvent);

	/** Refreshes after an asynchronous texture rebuild, including reimport, has produced the new CPU copy. */
	void HandleAssetsPostCompile(const TArray<FAssetCompileData>& Assets);

	FDelegateHandle ObjectPropertyChangedHandle;
	FDelegateHandle AssetPostCompileHandle;
	bool bApplyingHitMask = false;
#endif
};
