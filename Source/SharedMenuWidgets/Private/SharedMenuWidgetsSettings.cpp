// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedMenuWidgetsSettings.h"

#include "Icons/SharedKeyIconSet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedMenuWidgetsSettings)

namespace SharedMenuWidgetsSettingsPrivate
{
	// Runtime state kept off the settings object, which is what Project Settings edits and saves. Unset until a
	// project calls SetPreferredGamepadType, so DefaultGamepadType applies. Lives for the process, so it carries
	// across play-in-editor sessions until the editor restarts.
	TOptional<ESharedGamepadType> PreferredGamepadType;

	FSharedGamepadTypeChanged PreferredGamepadTypeChanged;
}

USharedKeyIconSet* USharedMenuWidgetsSettings::LoadKeyIconSet(const FKey& Key, const ESharedGamepadType GamepadType) const
{
	if (!Key.IsGamepadKey())
	{
		return KeyboardMouseKeyIconSet.LoadSynchronous();
	}

	const TSoftObjectPtr<USharedKeyIconSet>* GamepadSet = GamepadKeyIconSets.Find(GamepadType);
	return GamepadSet ? GamepadSet->LoadSynchronous() : nullptr;
}

void USharedMenuWidgetsSettings::SetPreferredGamepadType(const ESharedGamepadType InGamepadType)
{
	using namespace SharedMenuWidgetsSettingsPrivate;

	const ESharedGamepadType PreviousGamepadType = GetPreferredGamepadType();
	PreferredGamepadType = InGamepadType;

	if (PreviousGamepadType != InGamepadType)
	{
		PreferredGamepadTypeChanged.Broadcast(InGamepadType);
	}
}

ESharedGamepadType USharedMenuWidgetsSettings::GetPreferredGamepadType()
{
	using namespace SharedMenuWidgetsSettingsPrivate;

	return PreferredGamepadType.IsSet() ? PreferredGamepadType.GetValue() : GetDefault<USharedMenuWidgetsSettings>()->DefaultGamepadType;
}

FSharedGamepadTypeChanged& USharedMenuWidgetsSettings::OnPreferredGamepadTypeChanged()
{
	return SharedMenuWidgetsSettingsPrivate::PreferredGamepadTypeChanged;
}
