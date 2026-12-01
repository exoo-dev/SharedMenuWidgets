// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"
#include "SharedIcon.generated.h"

class UImage;
class UOverlay;
class UScaleBox;
class USizeBox;
class USharedTextBlock;
class USharedTextStyle;

/**
 * Basic icon: a background brush, a glyph brush and optional text, stacked in an overlay.
 * Desires its Width x Height and scales uniformly to fit a larger or smaller slot.
 * Builds its own widget tree, so it works straight from the palette; the text collapses while empty.
 */
UCLASS(PrioritizeCategories = "Shared Icon", meta = (DisplayName = "Shared Icon"))
class SHAREDMENUWIDGETS_API USharedIcon : public UUserWidget
{
	GENERATED_BODY()

public:
	USharedIcon(const FObjectInitializer& ObjectInitializer);

	virtual void SynchronizeProperties() override;


	/** Sets the icon's desired size in Slate units; a slot of another size scales it uniformly. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetIconSize(float InWidth, float InHeight);
	
	/** Sets the text. Empty text collapses it. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Icon")
	FText GetText() const { return Text; }

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetTextStyle(USharedTextStyle* InTextStyle);

	/** Sets the font used while no TextStyle is assigned. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetTextFont(const FSlateFontInfo& InTextFont);

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetTextColor(const FSlateColor& InTextColor);

	/** Moves the text from its centered position, in Slate units. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetTextOffset(FVector2D InTextOffset);

	/** Sets the spacing between text lines, as a fraction of the font's natural line height. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetTextLineHeight(float InTextLineHeight);

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetGlyphBrush(const FSlateBrush& InGlyphBrush);

	/** True scales the glyph to fit the icon, keeping its aspect ratio; false centers it at its brush image size. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetScaleGlyphToFit(bool bInScaleGlyphToFit);

	/** Moves the glyph from its centered position, in Slate units. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetGlyphOffset(FVector2D InGlyphOffset);

	/** Rotates the glyph around its center, in degrees clockwise. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetGlyphRotation(float InGlyphRotation);

	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Icon")
	void SetBackgroundBrush(const FSlateBrush& InBackgroundBrush);

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildWidgetTree();
	void ApplyIconSize();
	void ApplyGlyphScaling();
	void ApplyText();
	void ApplyTextTypography();

	/** Desired icon width in Slate units; a slot of another size scales the icon uniformly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon", meta = (AllowPrivateAccess = true, ClampMin = "1.0"))
	float Width = 32.0f;

	/** Desired icon height in Slate units; a slot of another size scales the icon uniformly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon", meta = (AllowPrivateAccess = true, ClampMin = "1.0"))
	float Height = 32.0f;

	/** Text drawn above the glyph. Empty text collapses it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true, MultiLine = true))
	FText Text;

	/** Shared typography for the text. When assigned, it overrides TextFont. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true))
	TObjectPtr<USharedTextStyle> TextStyle = nullptr;

	/** Font used while no TextStyle is assigned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true, EditCondition = "TextStyle == nullptr"))
	FSlateFontInfo TextFont;

	/** Text color. Overridden by a TextStyle that sets a font color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true))
	FSlateColor TextColor = FLinearColor::White;

	/**
	 * Moves the text from its centered position, in Slate units. Text is centered on the font's line box, not on the
	 * visible letter, so single capitals can sit off-center; nudge Y to compensate for the font in use.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true))
	FVector2D TextOffset = FVector2D::ZeroVector;

	/**
	 * Spacing between text lines, as a fraction of the font's natural line height. Lower it to tighten stacked
	 * labels such as "NUM LOCK"; the font's line height reserves room for accents and descenders a keycap rarely needs.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Text", meta = (AllowPrivateAccess = true, ClampMin = "0.1", UIMax = "1.5"))
	float TextLineHeight = 1.0f;

	/** Brush drawn centered above the background. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Glyph", meta = (AllowPrivateAccess = true))
	FSlateBrush GlyphBrush;

	/** Scales the glyph to fit the icon, keeping its aspect ratio. Off centers it at GlyphBrush's image size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Glyph", meta = (AllowPrivateAccess = true))
	bool bScaleGlyphToFit = true;

	/** Moves the glyph from its centered position, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Glyph", meta = (AllowPrivateAccess = true))
	FVector2D GlyphOffset = FVector2D::ZeroVector;

	/** Rotates the glyph around its center, in degrees clockwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Glyph", meta = (AllowPrivateAccess = true, UIMin = "-180.0", UIMax = "180.0"))
	float GlyphRotation = 0.0f;

	/** Brush filling the icon behind the glyph. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Icon|Background", meta = (AllowPrivateAccess = true))
	FSlateBrush BackgroundBrush;

	UPROPERTY(Transient)
	TObjectPtr<UScaleBox> IconScaleBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> IconSizeBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> IconOverlay = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> BackgroundImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UScaleBox> GlyphScaleBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> GlyphImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UScaleBox> TextScaleBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USharedTextBlock> TextBlock = nullptr;
};
