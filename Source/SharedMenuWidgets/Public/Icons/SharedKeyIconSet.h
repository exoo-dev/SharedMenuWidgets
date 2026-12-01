// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "SharedKeyIconSet.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class ESharedKeyIconBackground : uint8
{
	None,
	Keycap UMETA(DisplayName = "Set Keycap"),
	CustomBrush
};

UENUM(BlueprintType)
enum class ESharedKeyIconContent : uint8
{
	Text,
	Glyph
};

/** Presentation of one physical key, mouse button or gamepad button. */
USTRUCT(BlueprintType)
struct SHAREDMENUWIDGETS_API FSharedKeyIconDefinition
{
	GENERATED_BODY()

	/** Background drawn behind the text or glyph. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	ESharedKeyIconBackground Background = ESharedKeyIconBackground::None;

	/** Content drawn over the background. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	ESharedKeyIconContent Content = ESharedKeyIconContent::Glyph;

	/** Keycap width relative to its height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background",
		meta = (ClampMin = "1.0", EditCondition = "Background == ESharedKeyIconBackground::Keycap", EditConditionHides))
	float KeycapWidthRatio = 1.0f;

	/** Background used instead of the set's keycap brush. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background",
		meta = (EditCondition = "Background == ESharedKeyIconBackground::CustomBrush", EditConditionHides))
	FSlateBrush BackgroundBrush;

	/** Text displayed inside the background, including explicit line breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (MultiLine = true, EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	FText Text;

	/** Uses a per-key font instead of the set's Default Text Font, e.g. another typeface for gamepad A/B/X/Y letters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	bool bOverrideFont = false;

	/** Font for this key, including its size at Reference Icon Height. A font-size override still replaces the size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text && bOverrideFont", EditConditionHides))
	FSlateFontInfo FontOverride;

	/** Uses a per-key font size instead of the set's font size, e.g. smaller for long labels such as "Space". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	bool bOverrideFontSize = false;

	/** Font size in points at the set's Reference Icon Height; scales with the icon like the set's font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (ClampMin = "1.0", EditCondition = "Content == ESharedKeyIconContent::Text && bOverrideFontSize", EditConditionHides))
	float FontSizeOverride = 12.0f;

	/** Uses a per-key line spacing instead of the set's, e.g. tighter for stacked labels such as "NUM LOCK". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	bool bOverrideTextLineHeight = false;

	/** Spacing between text lines, as a fraction of the font's natural line height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (ClampMin = "0.1", UIMax = "1.5", EditCondition = "Content == ESharedKeyIconContent::Text && bOverrideTextLineHeight", EditConditionHides))
	float TextLineHeightOverride = 1.0f;

	/** Optical text adjustment relative to the requested icon height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	FVector2D TextOffset = FVector2D::ZeroVector;

	/** Uses a per-key text color instead of the set's default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text", EditConditionHides))
	bool bOverrideTextColor = false;

	/** Text color for keys such as colored gamepad face buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Text && bOverrideTextColor", EditConditionHides))
	FLinearColor TextColor = FLinearColor::White;

	/** Texture fitted into the icon while preserving its aspect ratio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Glyph", EditConditionHides))
	TObjectPtr<UTexture2D> GlyphTexture = nullptr;

	/** Multiplies the fitted glyph size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (ClampMin = "0.01", EditCondition = "Content == ESharedKeyIconContent::Glyph", EditConditionHides))
	float GlyphScale = 1.0f;

	/** Optical glyph adjustment relative to the requested icon height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Glyph", EditConditionHides))
	FVector2D GlyphOffset = FVector2D::ZeroVector;

	/** Rotates the glyph around its center, in degrees clockwise, e.g. one arrow texture for every arrow key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (UIMin = "-180.0", UIMax = "180.0", EditCondition = "Content == ESharedKeyIconContent::Glyph", EditConditionHides))
	float GlyphRotation = 0.0f;

	/** Uses a per-key glyph color instead of the set's default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Glyph", EditConditionHides))
	bool bOverrideGlyphColor = false;

	/** Glyph tint for this key, e.g. colored face buttons. White keeps full-color artwork unchanged. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glyph",
		meta = (EditCondition = "Content == ESharedKeyIconContent::Glyph && bOverrideGlyphColor", EditConditionHides))
	FLinearColor GlyphColor = FLinearColor::White;

	/**
	 * Plain-text name for this key, for displays that show text instead of icons (e.g. a rebind box), and for glyph
	 * keys whose texture is missing. Empty uses the key's engine name.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fallback")
	FText FallbackText;
};

/** One key fully resolved for one icon height. A widget applies these values as-is, with no further rules. */
USTRUCT(BlueprintType)
struct SHAREDMENUWIDGETS_API FSharedResolvedKeyIcon
{
	GENERATED_BODY()

	/** Final icon size: the requested height, and the width from the keycap ratio. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FVector2D Size = FVector2D::ZeroVector;

	/** Background filling the icon. No Draw Type when the key has none; outline and corners scaled to the height. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FSlateBrush Background;

	/** Glyph at its final image size with its tint applied. No Draw Type when the key shows text instead. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FSlateBrush Glyph;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FVector2D GlyphOffset = FVector2D::ZeroVector;

	/** Glyph rotation in degrees clockwise. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	float GlyphRotation = 0.0f;

	/** Text to draw. Empty when the glyph shows. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FText Text;

	/** Font with every override applied and its size scaled to the height. */
	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FSlateFontInfo Font;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FLinearColor TextColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	FVector2D TextOffset = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Resolved Key Icon")
	float TextLineHeight = 1.0f;
};

/** Maps physical keys to icon content and shared presentation defaults. */
UCLASS(BlueprintType, meta = (DisplayName = "Shared Key Icon Set"))
class SHAREDMENUWIDGETS_API USharedKeyIconSet : public UDataAsset
{
	GENERATED_BODY()

public:
	USharedKeyIconSet();

	/** Returns the definition authored for Key, if any. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Key Icon")
	bool FindDefinition(const FKey& Key, FSharedKeyIconDefinition& OutDefinition) const;

	/**
	 * Resolves how Key is drawn at IconHeight. Unmapped keys become a keycap with the key's name,
	 * and a glyph key with no texture falls back to its Fallback Text.
	 */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Key Icon")
	FSharedResolvedKeyIcon ResolveKeyIcon(const FKey& Key, float IconHeight) const;

	/** Plain-text name of Key for displays that show text instead of icons: its Fallback Text, else the key's engine name. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Key Icon")
	FText GetFallbackText(const FKey& Key) const;

	/** Definitions for the keyboard/mouse or gamepad family represented by this set. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mappings")
	TMap<FKey, FSharedKeyIconDefinition> KeyIcons;

	/** Background of keys using the Keycap background. Draw As Rounded Box gives fill, outline and corner radius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Keycap")
	FSlateBrush KeycapBackgroundBrush;

	/** Font for text keys and fallback labels. Its size applies at Reference Icon Height and scales with the icon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Text")
	FSlateFontInfo DefaultTextFont;

	/** Default spacing between text lines, as a fraction of the font's natural line height. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Text", meta = (ClampMin = "0.1", UIMax = "1.5"))
	float DefaultTextLineHeight = 1.0f;
	
	/** Default color for text content and fallback labels. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Text")
	FLinearColor DefaultTextColor = FLinearColor::White;
	
	/** Icon height at which the authored font size is used without scaling. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Text", meta = (ClampMin = "1.0"))
	float ReferenceIconHeight = 32.0f;
	
	/** Default tint for every glyph. White keeps the artwork's own colors. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Glyph")
	FLinearColor DefaultGlyphColor = FLinearColor::White;
};