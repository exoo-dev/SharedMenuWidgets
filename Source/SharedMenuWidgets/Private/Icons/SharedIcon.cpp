// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Icons/SharedIcon.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "SharedMenuWidgetsLog.h"
#include "Text/SharedTextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedIcon)

#define LOCTEXT_NAMESPACE "SharedIcon"

USharedIcon::USharedIcon(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A default brush draws as a white Image box; an icon without textures should draw nothing.
	GlyphBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	BackgroundBrush.DrawAs = ESlateBrushDrawType::NoDrawType;

	// Starts from the engine's Text Block font rather than an empty font that renders nothing.
	TextFont = GetDefault<UTextBlock>()->GetFont();
}

TSharedRef<SWidget> USharedIcon::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void USharedIcon::BuildWidgetTree()
{
	if (IconSizeBox || HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}

	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("SharedIconWidgetTree"), RF_Transient);
	}

	// The icon owns its layout, so its properties always have somewhere to go.
	if (WidgetTree->RootWidget)
	{
		UE_LOG(LogSharedMenuWidgets, Warning, TEXT("SharedIcon '%s' replaces the widget tree authored in its Blueprint with its own."), *GetPathName());
	}

	IconScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("IconScaleBox"));
	IconSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("IconSizeBox"));
	IconOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("IconOverlay"));
	BackgroundImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
	GlyphScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("GlyphScaleBox"));
	GlyphImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Glyph"));
	TextScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("TextScaleBox"));
	TextBlock = WidgetTree->ConstructWidget<USharedTextBlock>(USharedTextBlock::StaticClass(), TEXT("Text"));

	// The size box sets the desired size every layer is authored at; a slot of another size scales the whole icon
	// uniformly, so the glyph and text grow with the background instead of staying at their resolved size.
	WidgetTree->RootWidget = IconScaleBox;
	IconScaleBox->SetStretch(EStretch::ScaleToFit);
	if (UScaleBoxSlot* IconSizeBoxSlot = Cast<UScaleBoxSlot>(IconScaleBox->SetContent(IconSizeBox)))
	{
		IconSizeBoxSlot->SetHorizontalAlignment(HAlign_Center);
		IconSizeBoxSlot->SetVerticalAlignment(VAlign_Center);
	}

	IconSizeBox->SetContent(IconOverlay);

	UOverlaySlot* BackgroundSlot = IconOverlay->AddChildToOverlay(BackgroundImage);
	BackgroundSlot->SetHorizontalAlignment(HAlign_Fill);
	BackgroundSlot->SetVerticalAlignment(VAlign_Fill);

	// The scale box spans the icon and decides whether the glyph is fitted to it or kept at its brush size.
	UOverlaySlot* GlyphSlot = IconOverlay->AddChildToOverlay(GlyphScaleBox);
	GlyphSlot->SetHorizontalAlignment(HAlign_Fill);
	GlyphSlot->SetVerticalAlignment(VAlign_Fill);

	if (UScaleBoxSlot* GlyphImageSlot = Cast<UScaleBoxSlot>(GlyphScaleBox->SetContent(GlyphImage)))
	{
		GlyphImageSlot->SetHorizontalAlignment(HAlign_Center);
		GlyphImageSlot->SetVerticalAlignment(VAlign_Center);
	}

	// An overlay clamps a child larger than the icon to the icon's size and lays it out from the top-left, so a large
	// font drifts right and down. A scale box at Stretch None keeps the text's full size and centers it, overflowing evenly.
	UOverlaySlot* TextSlot = IconOverlay->AddChildToOverlay(TextScaleBox);
	TextSlot->SetHorizontalAlignment(HAlign_Fill);
	TextSlot->SetVerticalAlignment(VAlign_Fill);
	TextScaleBox->SetStretch(EStretch::None);

	if (UScaleBoxSlot* TextBlockSlot = Cast<UScaleBoxSlot>(TextScaleBox->SetContent(TextBlock)))
	{
		TextBlockSlot->SetHorizontalAlignment(HAlign_Center);
		TextBlockSlot->SetVerticalAlignment(VAlign_Center);
	}

	// Display only: hit-test invisible on the root covers every layer, so the icon never takes clicks from its host.
	IconScaleBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	// The last line is shortened like the others, so tightened multi-line text keeps an even block and stays centered.
	TextBlock->SetApplyLineHeightToBottomLine(true);
	TextBlock->SetJustification(ETextJustify::Center);
}

void USharedIcon::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	BuildWidgetTree();
	if (!IconSizeBox)
	{
		return;
	}

	ApplyIconSize();
	BackgroundImage->SetBrush(BackgroundBrush);
	GlyphImage->SetBrush(GlyphBrush);
	ApplyGlyphScaling();
	GlyphScaleBox->SetRenderTranslation(GlyphOffset);
	GlyphScaleBox->SetRenderTransformAngle(GlyphRotation);
	ApplyTextTypography();
	TextBlock->SetRenderTranslation(TextOffset);
	TextBlock->SetLineHeightPercentage(TextLineHeight);
	ApplyText();
}

void USharedIcon::SetIconSize(const float InWidth, const float InHeight)
{
	Width = FMath::Max(1.0f, InWidth);
	Height = FMath::Max(1.0f, InHeight);
	ApplyIconSize();
}

void USharedIcon::ApplyIconSize()
{
	if (!IconSizeBox)
	{
		return;
	}

	// The setters also raise the matching bOverride flags; without them the size box ignores the values.
	IconSizeBox->SetWidthOverride(Width);
	IconSizeBox->SetHeightOverride(Height);
}

void USharedIcon::SetText(const FText& InText)
{
	Text = InText;
	ApplyText();
}

void USharedIcon::SetTextStyle(USharedTextStyle* InTextStyle)
{
	TextStyle = InTextStyle;
	ApplyTextTypography();
}

void USharedIcon::SetTextFont(const FSlateFontInfo& InTextFont)
{
	TextFont = InTextFont;
	ApplyTextTypography();
}

void USharedIcon::ApplyTextTypography()
{
	if (!TextBlock)
	{
		return;
	}

	// TextFont and TextColor become the text block's own values, which show while no style covers them and what
	// clearing the style restores. The setters also push straight to Slate, so an unchanged style is re-applied over them.
	TextBlock->SetFont(TextFont);
	TextBlock->SetColorAndOpacity(TextColor);
	TextBlock->SetTextStyle(TextStyle);
	if (TextStyle)
	{
		TextBlock->SynchronizeProperties();
	}
}

void USharedIcon::SetTextColor(const FSlateColor& InTextColor)
{
	TextColor = InTextColor;
	ApplyTextTypography();
}

void USharedIcon::SetTextOffset(const FVector2D InTextOffset)
{
	TextOffset = InTextOffset;
	if (TextBlock)
	{
		// A render translation shifts the text without changing its layout, so the offset is exact.
		TextBlock->SetRenderTranslation(TextOffset);
	}
}

void USharedIcon::SetTextLineHeight(const float InTextLineHeight)
{
	TextLineHeight = FMath::Max(0.1f, InTextLineHeight);
	if (TextBlock)
	{
		TextBlock->SetLineHeightPercentage(TextLineHeight);
	}
}

void USharedIcon::SetGlyphBrush(const FSlateBrush& InGlyphBrush)
{
	GlyphBrush = InGlyphBrush;
	if (GlyphImage)
	{
		GlyphImage->SetBrush(GlyphBrush);
	}
}

void USharedIcon::SetScaleGlyphToFit(const bool bInScaleGlyphToFit)
{
	bScaleGlyphToFit = bInScaleGlyphToFit;
	ApplyGlyphScaling();
}

void USharedIcon::ApplyGlyphScaling()
{
	if (GlyphScaleBox)
	{
		GlyphScaleBox->SetStretch(bScaleGlyphToFit ? EStretch::ScaleToFit : EStretch::None);
	}
}

void USharedIcon::SetGlyphOffset(const FVector2D InGlyphOffset)
{
	GlyphOffset = InGlyphOffset;
	if (GlyphScaleBox)
	{
		// Translated outside the scale box, so the offset stays in Slate units whatever the glyph's scale.
		GlyphScaleBox->SetRenderTranslation(GlyphOffset);
	}
}

void USharedIcon::SetGlyphRotation(const float InGlyphRotation)
{
	GlyphRotation = InGlyphRotation;
	if (GlyphScaleBox)
	{
		// The render transform pivots on the scale box's center, which is the glyph's center.
		GlyphScaleBox->SetRenderTransformAngle(GlyphRotation);
	}
}

void USharedIcon::SetBackgroundBrush(const FSlateBrush& InBackgroundBrush)
{
	BackgroundBrush = InBackgroundBrush;
	if (BackgroundImage)
	{
		BackgroundImage->SetBrush(BackgroundBrush);
	}
}

void USharedIcon::ApplyText()
{
	if (!TextBlock)
	{
		return;
	}

	TextBlock->SetText(Text);
	TextBlock->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

#if WITH_EDITOR

const FText USharedIcon::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

#endif

#undef LOCTEXT_NAMESPACE
