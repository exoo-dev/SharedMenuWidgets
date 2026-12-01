// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Controls/SharedInputBox.h"

#include "Components/Button.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Icons/SharedKeyIcon.h"
#include "Text/SharedTextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputBox)

/**
 * Feeds a listening input box before any widget, the viewport or Enhanced Input sees the event,
 * so a menu's close key or a gameplay action cannot fire while a key is being captured.
 * After listening ends it stays until the inputs pressed meanwhile are released, and consumes only those releases.
 */
class FSharedInputBoxPreProcessor : public IInputProcessor
{
public:
	explicit FSharedInputBoxPreProcessor(USharedInputBox* InInputBox) : InputBox(InInputBox) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		USharedInputBox* Box = GetActiveBox(InKeyEvent.GetUserIndex());
		if (!Box)
		{
			return false;
		}

		const FKey Key = InKeyEvent.GetKey();
		if (Box->IsListening())
		{
			// Recorded before handling, since handling can end listening.
			Box->NoteInputPressed(Key);
			if (!InKeyEvent.IsRepeat())
			{
				Box->HandleInput(Key);
			}
			return true;
		}

		// No longer listening: only repeats of an input still held from the capture.
		return Box->InputsAwaitingRelease.Contains(Key);
	}

	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		USharedInputBox* Box = GetActiveBox(InKeyEvent.GetUserIndex());
		if (!Box)
		{
			return false;
		}

		const bool bWasListening = Box->IsListening();
		return Box->ConsumeInputRelease(InKeyEvent.GetKey()) || bWasListening;
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
	{
		// Stick and trigger axes are never captured: their direction and press buttons (Gamepad_LeftStick_Up,
		// Gamepad_LeftTrigger...) arrive as key events. Consumed so the stick cannot navigate away meanwhile.
		const USharedInputBox* Box = GetActiveBox(InAnalogInputEvent.GetUserIndex());
		return Box && Box->IsListening();
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		USharedInputBox* Box = GetActiveBox(MouseEvent.GetUserIndex());
		if (!Box || !Box->IsListening())
		{
			return false;
		}

		Box->NoteInputPressed(MouseEvent.GetEffectingButton());
		Box->HandleInput(MouseEvent.GetEffectingButton());
		return true;
	}

	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		// A second click right after the one that started listening arrives as a double click, not a press.
		return HandleMouseButtonDownEvent(SlateApp, MouseEvent);
	}

	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		USharedInputBox* Box = GetActiveBox(MouseEvent.GetUserIndex());
		if (!Box)
		{
			return false;
		}

		const bool bWasListening = Box->IsListening();
		return Box->ConsumeInputRelease(MouseEvent.GetEffectingButton()) || bWasListening;
	}

	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override
	{
		USharedInputBox* Box = GetActiveBox(InWheelEvent.GetUserIndex());
		if (!Box || !Box->IsListening())
		{
			return false;
		}

		// Wheel steps have no release to wait for.
		if (InWheelEvent.GetWheelDelta() != 0.0f)
		{
			Box->HandleInput(InWheelEvent.GetWheelDelta() > 0.0f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
		}
		return true;
	}

	virtual const TCHAR* GetDebugName() const override { return TEXT("SharedInputBox"); }

private:
	/** The box, while it listens or still awaits releases, for its owning user's input. */
	USharedInputBox* GetActiveBox(const int32 UserIndex) const
	{
		USharedInputBox* Box = InputBox.Get();
		return Box && (Box->IsListening() || Box->IsAwaitingReleases()) && Box->IsInputFromOwningUser(UserIndex) ? Box : nullptr;
	}

	TWeakObjectPtr<USharedInputBox> InputBox;
};

void USharedInputBox::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (CaptureButton)
	{
		CaptureButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCaptureButtonClicked);
	}
}

void USharedInputBox::NativePreConstruct()
{
	Super::NativePreConstruct();
	RefreshKeyDisplay();
	UpdateAppearance(true);
}

void USharedInputBox::NativeConstruct()
{
	Super::NativeConstruct();

	// Focus given to this box, by a parent's desired focus or SetFocus, is forwarded to the button that starts capture.
	if (CaptureButton && CaptureButton->GetIsFocusable())
	{
		SetDesiredFocusWidget(CaptureButton);
	}

	UpdateAppearance(true);
}

void USharedInputBox::NativeDestruct()
{
	// Removed mid-capture: the pre-processor must not keep swallowing input. Blueprint events must not run during
	// teardown, so this stops silently and drops any awaited releases.
	StopListening(false);
	ResetPreProcessor();

	bPointerOver = false;
	bInFocusPath = false;
	bIsHighlighted = false;

	Super::NativeDestruct();
}

void USharedInputBox::SetIsEnabled(const bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);

	if (!bInIsEnabled)
	{
		CancelListening();
	}
	UpdateAppearance(false);
}

void USharedInputBox::SetVisibility(const ESlateVisibility InVisibility)
{
	Super::SetVisibility(InVisibility);

	if (!IsVisible())
	{
		CancelListening();
	}
}

void USharedInputBox::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	SetInteractionState(true, bInFocusPath);
}

void USharedInputBox::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	SetInteractionState(false, bInFocusPath);
}

void USharedInputBox::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	SetInteractionState(bPointerOver, true);
}

void USharedInputBox::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	SetInteractionState(bPointerOver, false);

	// Focus moved elsewhere (closed, alt-tab, focus changed from code): nothing should stay captured.
	CancelListening();
}

FReply USharedInputBox::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Keys reach the box only while it is focused; the capture button handles Accept itself.
	if (!InKeyEvent.IsRepeat() && TryClearFromInput(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply USharedInputBox::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Buttons reach the box only while it is hovered; the capture button handles the left click itself.
	if (TryClearFromInput(InMouseEvent.GetEffectingButton()))
	{
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

bool USharedInputBox::TryClearFromInput(const FKey& Key)
{
	if (bIsListening || !ClearKeys.Contains(Key))
	{
		return false;
	}

	if (IsClearAllowed())
	{
		ClearKey();
	}
	else
	{
		OnKeyRejected.Broadcast(Key);
	}
	return true;
}

void USharedInputBox::HandleCaptureButtonClicked()
{
	StartListening();
}

void USharedInputBox::StartListening()
{
	if (bIsListening || !FSlateApplication::IsInitialized() || !GetIsEnabled() || !IsVisible())
	{
		return;
	}

	// Focus loss cancels the capture (see NativeOnRemovedFromFocusPath); a call from code may not have put it here.
	if (CaptureButton && !HasFocusedDescendants())
	{
		CaptureButton->SetFocus();
	}

	if (!PreProcessor)
	{
		PreProcessor = MakeShared<FSharedInputBoxPreProcessor>(this);
	}

	// Already registered when the previous capture's releases are still awaited.
	if (!bPreProcessorRegistered)
	{
		// PreGame runs after input-type detection, so icons still follow the device, and before gameplay and cursor processors.
		FSlateApplication::Get().RegisterInputPreProcessor(PreProcessor, EInputPreProcessorType::PreGame);
		bPreProcessorRegistered = true;
	}

	bIsListening = true;
	RefreshKeyDisplay();

	HandleListeningChanged(true);
	OnListeningChanged.Broadcast(true);
	UpdateAppearance(true);
}

void USharedInputBox::StopListening(const bool bNotify)
{
	if (!bIsListening)
	{
		return;
	}

	bIsListening = false;
	UnregisterPreProcessorIfIdle();
	RefreshKeyDisplay();

	if (bNotify)
	{
		HandleListeningChanged(false);
		OnListeningChanged.Broadcast(false);
		UpdateAppearance(true);
	}
}

void USharedInputBox::CancelListening()
{
	if (bIsListening)
	{
		StopListening(true);
		OnListeningCancelled.Broadcast();
	}
}

void USharedInputBox::NoteInputPressed(const FKey& Key)
{
	if (Key.IsValid())
	{
		InputsAwaitingRelease.Add(Key);
	}
}

bool USharedInputBox::ConsumeInputRelease(const FKey& Key)
{
	const bool bWasAwaited = InputsAwaitingRelease.Remove(Key) > 0;
	UnregisterPreProcessorIfIdle();
	return bWasAwaited;
}

void USharedInputBox::UnregisterPreProcessorIfIdle()
{
	if (bIsListening || !InputsAwaitingRelease.IsEmpty() || !bPreProcessorRegistered)
	{
		return;
	}

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(PreProcessor);
	}
	bPreProcessorRegistered = false;
}

void USharedInputBox::ResetPreProcessor()
{
	InputsAwaitingRelease.Reset();
	UnregisterPreProcessorIfIdle();
}

void USharedInputBox::SetKey(FKey InKey)
{
	CurrentKey = InKey;
	RefreshKeyDisplay();
}

bool USharedInputBox::IsKeyAccepted_Implementation(const FKey& Key) const
{
	return Key.IsGamepadKey() ? bAcceptGamepad : bAcceptKeyboardMouse;
}

bool USharedInputBox::IsClearAllowed_Implementation() const
{
	return true;
}

bool USharedInputBox::ClearKey()
{
	if (!IsClearAllowed())
	{
		return false;
	}

	// Clearing is a deliberate choice, so it ends listening even when there is no key to remove.
	StopListening(true);

	if (!CurrentKey.IsValid())
	{
		return false;
	}

	const FKey ClearedKey = CurrentKey;
	CurrentKey = EKeys::Invalid;
	RefreshKeyDisplay();

	OnKeyCleared.Broadcast(ClearedKey);
	return true;
}

void USharedInputBox::HandleInput(const FKey& Key)
{
	if (CancelKeys.Contains(Key))
	{
		CancelListening();
		return;
	}

	if (!IsKeyAccepted(Key))
	{
		OnKeyRejected.Broadcast(Key);
		return;
	}

	CurrentKey = Key;
	if (bStopListeningOnCapture)
	{
		StopListening(true);
	}
	else
	{
		RefreshKeyDisplay();
	}

	// Last, so a listener refusing the key can restore the previous one with SetKey.
	OnKeyCaptured.Broadcast(Key);
}

bool USharedInputBox::IsInputFromOwningUser(const int32 UserIndex) const
{
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	const TSharedPtr<const FSlateUser> SlateUser = LocalPlayer ? LocalPlayer->GetSlateUser() : nullptr;
	return !SlateUser || SlateUser->GetUserIndex() == UserIndex;
}

void USharedInputBox::RefreshKeyDisplay()
{
	const bool bHasKey = CurrentKey.IsValid();
	const bool bIsKeyboardKey = bHasKey && !CurrentKey.IsGamepadKey() && !CurrentKey.IsMouseButton();
	const bool bShowIcon = KeyIcon && !bIsListening && bHasKey && (bShowKeyboardIcons || !bIsKeyboardKey);

	if (KeyIcon)
	{
		if (bHasKey)
		{
			KeyIcon->SetKey(CurrentKey);
		}
		KeyIcon->SetVisibility(bShowIcon ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (KeyText)
	{
		if (bIsListening)
		{
			KeyText->SetText(ListeningText);
		}
		else
		{
			KeyText->SetText(bHasKey && !bShowIcon ? CurrentKey.GetDisplayName() : EmptyText);
		}

		// Visibility is only managed when the icon takes over the key; otherwise the template keeps its own setting.
		if (KeyIcon)
		{
			KeyText->SetVisibility(bShowIcon ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		}
	}
}

void USharedInputBox::SetInteractionState(const bool bInHovered, const bool bInFocused)
{
	if (bPointerOver != bInHovered || bInFocusPath != bInFocused)
	{
		bPointerOver = bInHovered;
		bInFocusPath = bInFocused;
		OnInteractionStateChanged.Broadcast(bPointerOver, bInFocusPath);
	}

	UpdateAppearance(false);
}

void USharedInputBox::UpdateAppearance(const bool bForceAppearanceUpdate)
{
	const bool bEnabled = GetIsEnabled();
	const bool bShouldBeHighlighted = bEnabled && (bPointerOver || bInFocusPath);

	bool bStateChanged = bLastEnabled != bEnabled;
	bLastEnabled = bEnabled;

	if (bIsHighlighted != bShouldBeHighlighted)
	{
		bIsHighlighted = bShouldBeHighlighted;
		OnHighlightChanged.Broadcast(bIsHighlighted);
		bStateChanged = true;
	}

	if (bStateChanged || bForceAppearanceUpdate)
	{
		OnAppearanceStateChanged(bIsHighlighted, bIsListening, bEnabled);
	}
}
