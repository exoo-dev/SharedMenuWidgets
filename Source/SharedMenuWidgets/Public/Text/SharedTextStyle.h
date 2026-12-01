// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateColor.h"
#include "SharedTextStyle.generated.h"

/** Reusable typography for Shared text widgets: a font, plus an optional color and drop shadow applied by display text where supported. */
UCLASS(BlueprintType, meta = (DisplayName = "Shared Menu Widgets - Text Style"))
class SHAREDMENUWIDGETS_API USharedTextStyle : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Font family, typeface, size, outline and letter spacing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style")
	FSlateFontInfo Font;

	/** Whether the style sets the text color. Off leaves the color to each widget. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style")
	bool bUsesFontColor = false;

	/** Text color and opacity. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style", meta = (EditCondition = "bUsesFontColor", EditConditionHides))
	FSlateColor FontColor = FLinearColor::White;

	/** Whether display text casts a drop shadow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style")
	bool bUsesDropShadow = false;

	/** The offset of the drop shadow at each size */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style", meta = (EditCondition = "bUsesDropShadow", EditConditionHides))
	FVector2D ShadowOffset = FVector2D(1.0f, 1.0f);

	/** The drop shadow color */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Text Style", meta = (EditCondition = "bUsesDropShadow", EditConditionHides))
	FLinearColor ShadowColor = FLinearColor::Black;
};