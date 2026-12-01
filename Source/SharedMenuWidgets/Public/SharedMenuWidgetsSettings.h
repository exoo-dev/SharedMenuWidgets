// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "SharedMenuWidgetsSettings.generated.h"

class USharedKeyIconSet;

/** Gamepad glyph family, selecting which key icon set represents gamepad keys. */
UENUM(BlueprintType)
enum class ESharedGamepadType : uint8
{
	Xbox,
	PlayStation,
	Switch
};

DECLARE_MULTICAST_DELEGATE_OneParam(FSharedGamepadTypeChanged, ESharedGamepadType);

/** Project-wide defaults for Shared Menu Widgets. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shared Menu Widgets"))
class SHAREDMENUWIDGETS_API USharedMenuWidgetsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** Loads the icon set for Key: keyboard and mouse keys use their set, gamepad keys use GamepadType's set. */
	USharedKeyIconSet* LoadKeyIconSet(const FKey& Key, ESharedGamepadType GamepadType) const;

	/**
	 * Sets the gamepad family key icons use at runtime, e.g. from the player's settings. Not saved, and the
	 * config DefaultGamepadType is left untouched. Broadcasts OnPreferredGamepadTypeChanged when the family changes.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Key Icon")
	static void SetPreferredGamepadType(ESharedGamepadType InGamepadType);

	/** Returns the family set by SetPreferredGamepadType, or DefaultGamepadType until it has been called. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Key Icon")
	static ESharedGamepadType GetPreferredGamepadType();

	/** Native event broadcast when the preferred gamepad family changes. */
	static FSharedGamepadTypeChanged& OnPreferredGamepadTypeChanged();

	/** Icon set used for keyboard and mouse keys. The asset stays unloaded until requested. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Key Icons")
	TSoftObjectPtr<USharedKeyIconSet> KeyboardMouseKeyIconSet;

	/** Icon set for each supported gamepad family. Assets stay unloaded until requested. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Key Icons")
	TMap<ESharedGamepadType, TSoftObjectPtr<USharedKeyIconSet>> GamepadKeyIconSets;

	/** Gamepad family used until the project calls SetPreferredGamepadType. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Key Icons")
	ESharedGamepadType DefaultGamepadType = ESharedGamepadType::Xbox;
};
