// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Icons/SharedKeyIcon.h"

#include "Components/TextBlock.h"
#include "Icons/SharedKeyIconSet.h"
#include "SharedMenuWidgetsSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedKeyIcon)

USharedKeyIcon::USharedKeyIcon(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITOR
	if (GIsEditor && !HasAnyFlags(RF_ClassDefaultObject))
	{
		ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &USharedKeyIcon::HandleObjectPropertyChanged);
	}
#endif
}

void USharedKeyIcon::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	RefreshKeyIcon();
}

void USharedKeyIcon::BeginDestroy()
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

#if WITH_EDITOR

void USharedKeyIcon::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent)
{
	// Any set edit refreshes rather than only the set in use: finding that set could load an asset on every unrelated
	// editor change. Settings edits can change which set is used, so they refresh too.
	if (Object && (Object->IsA<USharedKeyIconSet>() || Object == GetDefault<USharedMenuWidgetsSettings>()))
	{
		RefreshKeyIcon();
	}
}

#endif // WITH_EDITOR

void USharedKeyIcon::SetKey(const FKey InKey)
{
	Key = InKey;
	RefreshKeyIcon();
}

void USharedKeyIcon::SetIconHeight(const float InIconHeight)
{
	IconHeight = FMath::Max(1.0f, InIconHeight);
	RefreshKeyIcon();
}

void USharedKeyIcon::SetKeyIconSetOverride(USharedKeyIconSet* InSet)
{
	KeyIconSetOverride = InSet;
	RefreshKeyIcon();
}

USharedKeyIconSet* USharedKeyIcon::GetKeyIconSet() const
{
	if (KeyIconSetOverride)
	{
		return KeyIconSetOverride;
	}

	return GetDefault<USharedMenuWidgetsSettings>()->LoadKeyIconSet(Key, USharedMenuWidgetsSettings::GetPreferredGamepadType());
}

void USharedKeyIcon::NativeConstruct()
{
	Super::NativeConstruct();

	PreferredGamepadTypeChangedHandle = USharedMenuWidgetsSettings::OnPreferredGamepadTypeChanged().AddUObject(this, &ThisClass::HandlePreferredGamepadTypeChanged);

	// The family may have changed while this widget was off screen.
	RefreshKeyIcon();
}

void USharedKeyIcon::NativeDestruct()
{
	USharedMenuWidgetsSettings::OnPreferredGamepadTypeChanged().Remove(PreferredGamepadTypeChangedHandle);
	PreferredGamepadTypeChangedHandle.Reset();

	Super::NativeDestruct();
}

void USharedKeyIcon::HandlePreferredGamepadTypeChanged(const ESharedGamepadType NewGamepadType)
{
	// Keyboard and mouse keys, and icons with a forced set, do not depend on the gamepad family.
	if (!KeyIconSetOverride && Key.IsGamepadKey())
	{
		RefreshKeyIcon();
	}
}

void USharedKeyIcon::RefreshKeyIcon()
{
	FSlateBrush EmptyBrush;
	EmptyBrush.DrawAs = ESlateBrushDrawType::NoDrawType;

	const USharedKeyIconSet* KeyIconSet = Key.IsValid() ? GetKeyIconSet() : nullptr;
	if (!KeyIconSet)
	{
		// No key or no set configured: show the key's name in a neutral style, so a missing set is visible and no
		// previous set's typography carries over.
		FSlateFontInfo NeutralFont = GetDefault<UTextBlock>()->GetFont();
		NeutralFont.Size = IconHeight * 0.4f;

		SetIconSize(IconHeight, IconHeight);
		SetTextStyle(nullptr);
		SetTextFont(NeutralFont);
		SetTextColor(FLinearColor::White);
		SetBackgroundBrush(EmptyBrush);
		SetGlyphBrush(EmptyBrush);
		SetGlyphOffset(FVector2D::ZeroVector);
		SetGlyphRotation(0.0f);
		SetTextOffset(FVector2D::ZeroVector);
		SetTextLineHeight(1.0f);
		SetText(Key.IsValid() ? Key.GetDisplayName(false) : FText::GetEmpty());
		return;
	}

	const FSharedResolvedKeyIcon Resolved = KeyIconSet->ResolveKeyIcon(Key, IconHeight);

	SetIconSize(Resolved.Size.X, Resolved.Size.Y);
	SetBackgroundBrush(Resolved.Background);

	// The resolved glyph already carries its final image size, so the icon must not refit it.
	SetScaleGlyphToFit(false);
	SetGlyphBrush(Resolved.Glyph);
	SetGlyphOffset(Resolved.GlyphOffset);
	SetGlyphRotation(Resolved.GlyphRotation);

	SetTextStyle(nullptr);
	SetTextFont(Resolved.Font);
	SetTextColor(Resolved.TextColor);
	SetTextOffset(Resolved.TextOffset);
	SetTextLineHeight(Resolved.TextLineHeight);
	SetText(Resolved.Text);
}
