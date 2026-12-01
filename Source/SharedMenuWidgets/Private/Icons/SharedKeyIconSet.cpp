// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Icons/SharedKeyIconSet.h"

#include "Engine/Texture2D.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedKeyIconSet)

namespace SharedKeyIconSetPrivate
{
	FSlateBrush MakeEmptyBrush()
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
		return Brush;
	}

	/** Brush outline width and corner radii are fixed Slate units, so they are scaled to keep the authored proportions. */
	FSlateBrush ScaleBackgroundBrush(FSlateBrush Brush, const float HeightScale)
	{
		Brush.OutlineSettings.Width *= HeightScale;
		Brush.OutlineSettings.CornerRadii *= HeightScale;
		return Brush;
	}

	/** Fits the texture into the icon while preserving its aspect ratio, then applies the per-key scale. */
	FVector2D FitGlyphSize(const UTexture2D& Texture, const FVector2D& IconSize, const float GlyphScale)
	{
		const FVector2D TextureSize(Texture.GetSurfaceWidth(), Texture.GetSurfaceHeight());
		if (TextureSize.X <= 0.0f || TextureSize.Y <= 0.0f)
		{
			return IconSize * GlyphScale;
		}

		const float FitScale = FMath::Min(IconSize.X / TextureSize.X, IconSize.Y / TextureSize.Y);
		return TextureSize * FitScale * GlyphScale;
	}

	FSlateFontInfo ScaleFont(FSlateFontInfo Font, const float HeightScale)
	{
		Font.Size *= HeightScale;
		return Font;
	}
}

USharedKeyIconSet::USharedKeyIconSet()
{
	// A usable keycap out of the box: dark rounded box with a thin light outline, instead of a plain white Image box.
	KeycapBackgroundBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	KeycapBackgroundBrush.TintColor = FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);
	KeycapBackgroundBrush.OutlineSettings = FSlateBrushOutlineSettings(4.0f, FLinearColor::White, 1.0f);
}

bool USharedKeyIconSet::FindDefinition(const FKey& Key, FSharedKeyIconDefinition& OutDefinition) const
{
	if (const FSharedKeyIconDefinition* Definition = KeyIcons.Find(Key))
	{
		OutDefinition = *Definition;
		return true;
	}

	return false;
}

FSharedResolvedKeyIcon USharedKeyIconSet::ResolveKeyIcon(const FKey& Key, const float IconHeight) const
{
	using namespace SharedKeyIconSetPrivate;

	const float Height = FMath::Max(1.0f, IconHeight);
	const float HeightScale = Height / FMath::Max(1.0f, ReferenceIconHeight);

	FSharedResolvedKeyIcon Resolved;
	Resolved.Glyph = MakeEmptyBrush();
	Resolved.Font = ScaleFont(DefaultTextFont, HeightScale);
	Resolved.TextColor = DefaultTextColor;
	Resolved.TextLineHeight = DefaultTextLineHeight;

	const FSharedKeyIconDefinition* Definition = KeyIcons.Find(Key);
	if (!Definition)
	{
		// Unmapped keys still read as keys: the set's keycap with the engine's short key name.
		Resolved.Size = FVector2D(Height, Height);
		Resolved.Background = ScaleBackgroundBrush(KeycapBackgroundBrush, HeightScale);
		Resolved.Text = Key.GetDisplayName(false);
		return Resolved;
	}

	const float WidthRatio = Definition->Background == ESharedKeyIconBackground::Keycap ? Definition->KeycapWidthRatio : 1.0f;
	Resolved.Size = FVector2D(Height * WidthRatio, Height);

	switch (Definition->Background)
	{
	case ESharedKeyIconBackground::Keycap:
		Resolved.Background = ScaleBackgroundBrush(KeycapBackgroundBrush, HeightScale);
		break;
	case ESharedKeyIconBackground::CustomBrush:
		Resolved.Background = ScaleBackgroundBrush(Definition->BackgroundBrush, HeightScale);
		break;
	default:
		Resolved.Background = MakeEmptyBrush();
		break;
	}

	if (Definition->Content == ESharedKeyIconContent::Glyph)
	{
		if (UTexture2D* GlyphTexture = Definition->GlyphTexture)
		{
			Resolved.Glyph.SetResourceObject(GlyphTexture);
			Resolved.Glyph.DrawAs = ESlateBrushDrawType::Image;
			Resolved.Glyph.ImageSize = FitGlyphSize(*GlyphTexture, Resolved.Size, Definition->GlyphScale);
			Resolved.Glyph.TintColor = Definition->bOverrideGlyphColor ? Definition->GlyphColor : DefaultGlyphColor;
			Resolved.GlyphOffset = Definition->GlyphOffset * HeightScale;
			Resolved.GlyphRotation = Definition->GlyphRotation;
			return Resolved;
		}

		// Missing glyph art: the per-key text options are hidden in glyph mode, so the fallback uses the set's defaults.
		Resolved.Text = GetFallbackText(Key);
		return Resolved;
	}

	Resolved.Text = Definition->Text.IsEmpty() ? Key.GetDisplayName(false) : Definition->Text;

	FSlateFontInfo Font = Definition->bOverrideFont ? Definition->FontOverride : DefaultTextFont;
	if (Definition->bOverrideFontSize)
	{
		Font.Size = Definition->FontSizeOverride;
	}

	Resolved.Font = ScaleFont(Font, HeightScale);
	Resolved.TextColor = Definition->bOverrideTextColor ? Definition->TextColor : DefaultTextColor;
	Resolved.TextOffset = Definition->TextOffset * HeightScale;
	Resolved.TextLineHeight = Definition->bOverrideTextLineHeight ? Definition->TextLineHeightOverride : DefaultTextLineHeight;
	return Resolved;
}

FText USharedKeyIconSet::GetFallbackText(const FKey& Key) const
{
	const FSharedKeyIconDefinition* Definition = KeyIcons.Find(Key);
	return Definition && !Definition->FallbackText.IsEmpty() ? Definition->FallbackText : Key.GetDisplayName(false);
}
