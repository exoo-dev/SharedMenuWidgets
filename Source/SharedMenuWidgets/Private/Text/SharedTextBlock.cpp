// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Text/SharedTextBlock.h"

#include "Widgets/Text/STextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedTextBlock)

#define LOCTEXT_NAMESPACE "SharedTextBlock"

USharedTextBlock::USharedTextBlock()
{
#if WITH_EDITOR
	if (GIsEditor && !HasAnyFlags(RF_ClassDefaultObject))
	{
		ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &USharedTextBlock::HandleObjectPropertyChanged);
	}
#endif
}

void USharedTextBlock::SynchronizeProperties()
{
	// Super pushes the inherited UTextBlock properties to the Slate widget
	// first. When a style is assigned, ApplyTextStyle() overrides those values
	// afterwards. When no style is assigned, Super's push is what's left in
	// effect - this is what makes the native fields authoritative when unset.
	Super::SynchronizeProperties();

	ApplyTextStyle();
	RefreshAutoCollapse();
}

void USharedTextBlock::BeginDestroy()
{
#if WITH_EDITOR
	if (ObjectPropertyChangedHandle.IsValid())
	{
		FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ObjectPropertyChangedHandle);
		ObjectPropertyChangedHandle.Reset();
	}
#endif

	Super::BeginDestroy();
}

void USharedTextBlock::SetTextStyle(USharedTextStyle* InTextStyle)
{
	if (TextStyle == InTextStyle)
	{
		return;
	}

	TextStyle = InTextStyle;

	// Clearing the style (InTextStyle == nullptr) must restore native
	// appearance, not merely stop applying a style: re-running
	// SynchronizeProperties() re-pushes Super's inherited properties to the
	// live Slate widget, undoing whatever the previous style had applied.
	// Assigning a style also goes through the full resync so ordering (native
	// push, then style override) stays identical in both directions.
	SynchronizeProperties();
}

void USharedTextBlock::OnTextChanged()
{
	Super::OnTextChanged();
	RefreshAutoCollapse();
}

void USharedTextBlock::ApplyTextStyle()
{
	if (!IsValid(TextStyle) || !MyTextBlock.IsValid())
	{
		return;
	}

	// Applied to the Slate widget rather than through the inherited UTextBlock
	// setters on purpose: those write the native UPROPERTYs, which would destroy
	// the values SetTextStyle(nullptr) restores. Individual setters rather than
	// STextBlock::SetTextStyle, which replaces the whole struct and would reset
	// the highlight and underline fields the style does not cover.
	MyTextBlock->SetFont(TextStyle->Font);

	// Without a style color, the native color pushed by Super stays in effect.
	if (TextStyle->bUsesFontColor)
	{
		MyTextBlock->SetColorAndOpacity(TextStyle->FontColor);
	}

	if (TextStyle->bUsesDropShadow)
	{
		MyTextBlock->SetShadowOffset(TextStyle->ShadowOffset);
		MyTextBlock->SetShadowColorAndOpacity(TextStyle->ShadowColor);
	}
	else
	{
		MyTextBlock->SetShadowOffset(FVector2D::ZeroVector);
		MyTextBlock->SetShadowColorAndOpacity(FLinearColor::Transparent);
	}
}

void USharedTextBlock::RefreshAutoCollapse()
{
	if (!bAutoCollapseWithEmptyText)
	{
		return;
	}

	SetVisibility(GetText().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
}

#if WITH_EDITOR

const FText USharedTextBlock::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

bool USharedTextBlock::CanEditChange(const FProperty* InProperty) const
{
	if (IsValid(TextStyle) && InProperty)
	{
		// Inherited UTextBlock rows covered by the style asset. Locked ONLY
		// while a style is assigned - it is the single source of truth for
		// these while present. With no style assigned, these fall through to
		// Super and remain editable/authoritative (native UTextBlock behavior).
		// Names are string-matched because they are private in the base class.
		static const TSet<FName> StyleCoveredProperties = {
			FName(TEXT("Font")),
			FName(TEXT("ShadowOffset")),
			FName(TEXT("ShadowColorAndOpacity")),
		};

		if (StyleCoveredProperties.Contains(InProperty->GetFName()))
		{
			return false;
		}

		// The color is covered only when the style opts into it.
		if (TextStyle->bUsesFontColor && InProperty->GetFName() == FName(TEXT("ColorAndOpacity")))
		{
			return false;
		}
	}

	return Super::CanEditChange(InProperty);
}

void USharedTextBlock::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent)
{
	// Resync when our style asset is edited, so open designers reflect style
	// edits live. Irrelevant while no style is assigned (Object never matches
	// a null TextStyle).
	if (Object && Object == TextStyle)
	{
		SynchronizeProperties();
	}
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
