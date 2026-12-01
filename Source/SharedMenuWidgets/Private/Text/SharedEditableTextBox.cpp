// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Text/SharedEditableTextBox.h"

#include "Styling/SlateTypes.h"
#include "Widgets/Input/SEditableTextBox.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedEditableTextBox)

#define LOCTEXT_NAMESPACE "SharedEditableTextBox"

USharedEditableTextBox::USharedEditableTextBox()
{
#if WITH_EDITOR
	if (GIsEditor && !HasAnyFlags(RF_ClassDefaultObject))
	{
		ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &USharedEditableTextBox::HandleObjectPropertyChanged);
	}
#endif
}

void USharedEditableTextBox::SynchronizeProperties()
{
	// Super pushes the native WidgetStyle; the shared style then overrides only the font.
	Super::SynchronizeProperties();

	ApplyTextStyle();
}

void USharedEditableTextBox::BeginDestroy()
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

void USharedEditableTextBox::SetTextStyle(USharedTextStyle* InTextStyle)
{
	if (TextStyle == InTextStyle)
	{
		return;
	}

	TextStyle = InTextStyle;

	SynchronizeProperties();
}

void USharedEditableTextBox::ApplyTextStyle()
{
	if (!MyEditableTextBlock.IsValid())
	{
		return;
	}

	// The inner text binds its font to the box's font override, falling back to WidgetStyle's text font, so the
	// text block style alone never reaches the rendered font. UMG never sets this override itself, so clearing
	// it with an unset attribute hands the font back to the authored WidgetStyle.
	MyEditableTextBlock->SetFont(IsValid(TextStyle) ? TAttribute<FSlateFontInfo>(TextStyle->Font) : TAttribute<FSlateFontInfo>());
}

#if WITH_EDITOR

const FText USharedEditableTextBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

bool USharedEditableTextBox::CanEditChange(const FProperty* InProperty) const
{
	// Locks the WidgetStyle font row the style asset covers, only while a style is assigned.
	if (IsValid(TextStyle) && InProperty && InProperty->GetOwnerStruct() == FTextBlockStyle::StaticStruct()
		&& InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(FTextBlockStyle, Font))
	{
		return false;
	}

	return Super::CanEditChange(InProperty);
}

void USharedEditableTextBox::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent)
{
	if (Object && Object == TextStyle)
	{
		SynchronizeProperties();
	}
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
