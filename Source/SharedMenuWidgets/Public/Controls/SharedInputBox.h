// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "SharedInputBox.generated.h"

class FSharedInputBoxPreProcessor;
class UButton;
class USharedKeyIcon;
class USharedTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedInputBoxKeyEvent, FKey, Key);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedInputBoxListeningCancelled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedInputBoxListeningChanged, bool, bIsListening);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedInputBoxHighlightChanged, bool, bIsHighlighted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSharedInputBoxInteractionStateChanged, bool, bHovered, bool, bFocused);

/**
 * Captures the next key, mouse button, wheel step or gamepad button and shows it.
 * While listening, every input of the owning player is consumed before any widget or the game sees it, and so are
 * the releases of inputs pressed meanwhile, even after listening ends.
 * Holds no binding logic: override IsKeyAccepted to validate, and react to OnKeyCaptured.
 * Requires: CaptureButton, KeyText. Optional: KeyIcon.
 */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Input Box")
class SHAREDMENUWIDGETS_API USharedInputBox : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void SetIsEnabled(bool bInIsEnabled) override;
	virtual void SetVisibility(ESlateVisibility InVisibility) override;

	/** Waits for the next input. Clicking CaptureButton calls this. Ignored while disabled or hidden. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Input Box")
	void StartListening();

	/** Stops waiting without capturing and broadcasts OnListeningCancelled. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Input Box")
	void CancelListening();

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Input Box")
	bool IsListening() const { return bIsListening; }

	/** Shows Key without validating it; an invalid key shows EmptyText. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Input Box")
	void SetKey(FKey InKey);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Input Box")
	FKey GetKey() const { return CurrentKey; }

	/**
	 * Empties the current key, as pressing one of ClearKeys does, and stops listening.
	 * Returns false when IsClearAllowed refuses, which leaves everything unchanged, or when there was no key to clear.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Input Box")
	bool ClearKey();

	/** True while the box is hovered or in the focus path, and enabled. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Input Box")
	bool IsHighlighted() const { return bIsHighlighted; }

	/** An accepted input, after it became the current key. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxKeyEvent OnKeyCaptured;

	/** An input refused by IsKeyAccepted while listening, which keeps listening, or a clear key refused by IsClearAllowed. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxKeyEvent OnKeyRejected;

	/** A non-empty key became empty, by ClearKeys or ClearKey. Key is the one removed. Cancelling never clears. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxKeyEvent OnKeyCleared;

	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxListeningCancelled OnListeningCancelled;

	/** Listening started or ended, by capture, cancellation, focus loss, disabling or hiding. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxListeningChanged OnListeningChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxHighlightChanged OnHighlightChanged;

	/** Hover or focus changed. Focused means the box or a child is in the focus path. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Input Box|Events")
	FSharedInputBoxInteractionStateChanged OnInteractionStateChanged;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Validation hook. By default, accepts any key from an enabled device family. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedMenuWidgets|Input Box")
	bool IsKeyAccepted(const FKey& Key) const;

	/** Clearing policy, e.g. refuse for actions that must stay bound. By default, clearing is always allowed. */
	UFUNCTION(BlueprintNativeEvent, Category = "SharedMenuWidgets|Input Box")
	bool IsClearAllowed() const;

	/** Initializes appearance and updates it on transitions. Enabled reports this widget's own flag. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Input Box")
	void OnAppearanceStateChanged(bool bInHighlighted, bool bInListening, bool bInEnabled);

	/** Overridable counterpart of OnListeningChanged, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Input Box", meta = (DisplayName = "Listening Changed"))
	void HandleListeningChanged(bool bInListening);

	/** Shown while waiting for input. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Input Box")
	FText ListeningText = NSLOCTEXT("SharedInputBox", "ListeningText", "Press a key");

	/** Shown when there is no current key. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shared Input Box")
	FText EmptyText = NSLOCTEXT("SharedInputBox", "EmptyText", "None");

	/**
	 * Inputs that empty the key before listening starts: keys and gamepad buttons while the box is focused,
	 * mouse buttons while it is hovered. While listening they are bound like any other input.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	TArray<FKey> ClearKeys = { EKeys::Delete, EKeys::BackSpace, EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Left };

	/** Inputs that stop listening, leaving the key unchanged, instead of being captured. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	TArray<FKey> CancelKeys = { EKeys::Escape, EKeys::Gamepad_FaceButton_Right };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	bool bAcceptKeyboardMouse = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	bool bAcceptGamepad = true;

	/** If false, the box keeps listening after a capture until cancelled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	bool bStopListeningOnCapture = true;

	/** If false, keyboard keys show as text on KeyText; mouse and gamepad keys keep their icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shared Input Box")
	bool bShowKeyboardIcons = true;

	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UButton> CaptureButton;

	/** Listening and empty messages, and the key's name when no icon is shown. Typography is set on this text block. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<USharedTextBlock> KeyText;

	/** Optional: shows the current key as an icon instead of its name. KeyText then shows only the messages. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<USharedKeyIcon> KeyIcon;

private:
	friend FSharedInputBoxPreProcessor;

	UFUNCTION()
	void HandleCaptureButtonClicked();

	/** Clears the key when Key is a clear key and the box is not listening. Returns whether Key was a clear key. */
	bool TryClearFromInput(const FKey& Key);

	/** Cancels, validates or captures one input. */
	void HandleInput(const FKey& Key);

	/**
	 * Leaves the listening state. The pre-processor stays registered until every input pressed while listening is
	 * released, so those releases cannot reach widgets, the game or Enhanced Input.
	 */
	void StopListening(bool bNotify);

	/** An input pressed while listening, whose release must be consumed. */
	void NoteInputPressed(const FKey& Key);

	/** Consumes the release of an input pressed while listening. Returns true when it was one. */
	bool ConsumeInputRelease(const FKey& Key);

	/** True while releases of inputs pressed during listening are still awaited. */
	bool IsAwaitingReleases() const { return !InputsAwaitingRelease.IsEmpty(); }

	/** Unregisters the pre-processor once nothing is listening and no release is awaited. */
	void UnregisterPreProcessorIfIdle();

	/** Unregisters immediately and forgets awaited releases, for teardown. */
	void ResetPreProcessor();

	/** True for input from the Slate user of the owning player, or from anyone when the box has no owning player. */
	bool IsInputFromOwningUser(int32 UserIndex) const;

	/** Shows the message or the key: on KeyIcon when bound and a key is shown, otherwise on KeyText. */
	void RefreshKeyDisplay();

	/** Broadcasts OnInteractionStateChanged when either value changes, then refreshes the appearance. */
	void SetInteractionState(bool bInHovered, bool bInFocused);

	void UpdateAppearance(bool bForceAppearanceUpdate);

	FKey CurrentKey = EKeys::Invalid;
	bool bIsListening = false;
	bool bPreProcessorRegistered = false;

	/** Inputs pressed while listening and not yet released. */
	TSet<FKey> InputsAwaitingRelease;

	bool bPointerOver = false;
	bool bInFocusPath = false;
	bool bIsHighlighted = false;
	bool bLastEnabled = true;

	/** Kept for the box's lifetime so it can unregister itself mid-event. */
	TSharedPtr<FSharedInputBoxPreProcessor> PreProcessor;
};
