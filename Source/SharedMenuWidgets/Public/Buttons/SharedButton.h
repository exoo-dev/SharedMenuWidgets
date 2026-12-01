// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "SharedButton.generated.h"

class UButton;
class USharedTextBlock;
class USharedButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedButtonClicked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedButtonFocusEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedButtonHighlightChanged, bool, bIsHighlighted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedButtonSelectionChanged, bool, bIsSelected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedButtonPressedChanged, bool, bIsPressed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedButtonEnabledChanged, bool, bIsEnabled);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSharedButtonHoldProgress, float, Progress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedButtonHoldEvent);
DECLARE_MULTICAST_DELEGATE_OneParam(FSharedButtonClickedNative, USharedButton*);

/** Input that pressed the button, captured from preview events because UButton does not report it. */
enum class ESharedButtonPressSource : uint8
{
	None,
	LeftMouse,
	Accept,
	Other
};

/** Publishes interaction state from a designer-owned button for Blueprint appearance. */
UCLASS(Abstract, Blueprintable, PrioritizeCategories = "Shared Button")
class SHAREDMENUWIDGETS_API USharedButton : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void SetIsEnabled(bool bInIsEnabled) override;

	/** Updates the label when the template includes ButtonText. */
	UFUNCTION(BlueprintSetter, Category = "SharedMenuWidgets|Button")
	void SetButtonLabel(const FText& InLabel);

	/** Returns the label assigned to the button. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	FText GetButtonLabel() const { return ButtonLabel; }

	/** True while the interaction surface is hovered or directly focused by any user. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool IsHighlighted() const { return bIsHighlighted; }

	/** True while the interaction surface is directly focused by any user. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool IsFocused() const { return bIsFocused; }

	/** True between a press and its release or cancellation. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool IsPressed() const { return bIsPressed; }

	/** Updates persistent selection and broadcasts only when the value changes. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Button")
	void SetSelected(bool bInSelected);

	/** Returns the persistent selected state. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool IsSelected() const { return bIsSelected; }

	/** Requires the button to be held for HoldDuration before it activates. Turning it off cancels an active hold. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Button")
	void SetRequiresHold(bool bInRequiresHold);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool RequiresHold() const { return bRequiresHold; }

	/** Sets the hold time in seconds. An active hold keeps the duration it started with. */
	UFUNCTION(BlueprintCallable, Category = "SharedMenuWidgets|Button")
	void SetHoldDuration(float InHoldDuration);

	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	float GetHoldDuration() const { return HoldDuration; }

	/** True while a hold is in progress. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	bool IsHolding() const { return HoldTickerHandle.IsValid(); }

	/** Hold progress from 0 to 1. A completed hold stays at 1 until release; otherwise 0 when no hold is in progress. */
	UFUNCTION(BlueprintPure, Category = "SharedMenuWidgets|Button")
	float GetHoldProgress() const { return HoldProgress; }

	/** Configures focusability before the interaction surface builds its Slate widget. */
	void SetInternalButtonFocusable(bool bInIsFocusable) const;

	/** Sender-aware click event for dynamically composed controls. */
	FSharedButtonClickedNative NativeOnClicked;

	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonClicked OnClicked;

	/** The interaction surface received focus from any user, e.g. by keyboard or gamepad navigation. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonFocusEvent OnFocused;

	/** The interaction surface lost focus from every user. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonFocusEvent OnUnfocused;

	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonHighlightChanged OnHighlightChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonSelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonPressedChanged OnPressedChanged;

	/** Changes to this wrapper's own enabled flag; ancestor disabling is not observed. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonEnabledChanged OnEnabledChanged;

	/** Hold progress from 0 to 1: 0 when a hold starts or is cancelled, 1 when it completes. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonHoldProgress OnHoldProgress;

	/** The hold reached its duration; OnClicked follows. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonHoldEvent OnHoldCompleted;

	/** The hold ended early: released, pointer left, disabled or hidden (including by an ancestor), or interaction lost. */
	UPROPERTY(BlueprintAssignable, Category = "Shared Button|Events")
	FSharedButtonHoldEvent OnHoldCancelled;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;

#if WITH_EDITOR
	virtual void PostCDOCompiled(const FPostCDOCompiledContext& Context) override;
#endif

	/** Required interaction and navigation surface. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidget))
	TObjectPtr<UButton> Button;

	/** Optional label; image-only templates can omit it. Enable auto-collapse on the label to hide empty text. */
	UPROPERTY(BlueprintReadOnly, Category = "Components", meta = (BindWidgetOptional))
	TObjectPtr<USharedTextBlock> ButtonText;

	/** Text supplied to ButtonText when present. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetButtonLabel, Category = "Shared Button|Text", meta = (MultiLine = true, EditCondition = "bHasButtonText", EditConditionHides, HideEditConditionToggle))
	FText ButtonLabel;

#if WITH_EDITORONLY_DATA
	/** Whether the Blueprint's tree has a ButtonText; the label property is hidden without one. Refreshed on compile. */
	UPROPERTY(Transient)
	bool bHasButtonText = true;
#endif
	
	/**
	 * Activates only after the button is held for HoldDuration, e.g. destructive or confirming actions.
	 * A left mouse press or any Accept key (Enter, Space, gamepad A or Cross) starts a hold.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Button|Hold")
	bool bRequiresHold = false;

	/** Seconds the button must be held. Real time, so it also runs while the game is paused. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Button|Hold", meta = (ClampMin = "0.05", Units = "s", EditCondition = "bRequiresHold"))
	float HoldDuration = 1.0f;

	/** Cancels the hold when the pointer leaves the button while held. Keyboard and gamepad holds are unaffected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Button|Hold", meta = (EditCondition = "bRequiresHold"))
	bool bCancelHoldOnPointerLeave = true;

	/**
	* Left navigation deselects and Right selects while the button is focused, e.g. for a toggle switch.
	* Follows Slate's resolved navigation, so a custom navigation config applies; Up and Down still move focus.
	*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared Button|Advanced")
	bool bSelectWithHorizontalNavigation = false;
	
	/** Initializes appearance and updates it on transitions. Enabled reports this wrapper's own flag. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Button")
	void OnAppearanceStateChanged(bool bInHighlighted, bool bInPressed, bool bInSelected, bool bInEnabled);

	/** Overridable counterpart of OnSelectionChanged, called just before it broadcasts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SharedMenuWidgets|Button", meta = (DisplayName = "Handle Selection Changed"))
	void HandleSelectionChanged(bool bInSelected);

	/** Starts specialized press behavior. */
	virtual void NativeOnButtonPressed() {}
	/** Ends specialized press behavior, including cancellation when disabled or removed. */
	virtual void NativeOnButtonReleased() {}

	void ApplyButtonLabel();

private:
	bool bIsFocused = false;
	bool bIsHighlighted = false;
	bool bIsPressed = false;
	bool bIsSelected = false;
	bool bLastCachedEnabled = true;

	void UpdateAllStates(bool bForceAppearanceUpdate);

	/** True while any user focuses the interaction surface itself, including a focus change still being announced. */
	bool IsButtonDirectlyFocused() const;

	/** User whose focus is changing while Slate announces it, and whether that change lands on the interaction surface. */
	int32 FocusChangingUserIndex = INDEX_NONE;
	bool bFocusChangingToButton = false;

	/** Single activation path for normal clicks and completed holds, so each fires OnClicked once. */
	void Activate();

	void StartHold();
	bool TickHold(float DeltaTime);

	/** Ends a hold that did not complete. Silent during teardown, where Blueprint events must not run. */
	void CancelHold(bool bBroadcast);

	/** Ends the press's hold: cancels an unfinished one, and forgets a completed one without broadcasting. */
	void EndHoldOnRelease(bool bBroadcast);

	/** False once the hold can no longer complete: no longer pressed, effectively disabled or hidden, or the pointer left. */
	bool IsHoldInteractionValid() const;

	/** Enabled, visible and attached, including every ancestor: the button could still be used. */
	bool IsButtonInteractable() const;

	/** Input recorded by the preview events for the press that follows. */
	ESharedButtonPressSource PendingPressSource = ESharedButtonPressSource::None;

	FTSTicker::FDelegateHandle HoldTickerHandle;
	float HoldProgress = 0.0f;
	float ActiveHoldDuration = 0.0f;

	/** Platform time when the hold's press happened; elapsed time is measured from it, not accumulated per tick. */
	double HoldStartTime = 0.0;

	/** Changes with every hold start and end, so a callback that cancels or restarts the hold stops the old tick. */
	uint32 HoldSerial = 0;

	/** The current hold came from the left mouse button, so pointer-leave cancellation applies to it. */
	bool bHoldFromPointer = false;

	/** The current press started as a hold, so its native release click is ignored even if hold mode changes. */
	bool bSuppressNextClick = false;

	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleButtonHovered();

	UFUNCTION()
	void HandleButtonUnhovered();

	UFUNCTION()
	void HandleButtonPressed();

	UFUNCTION()
	void HandleButtonReleased();

	/** Applies a horizontal selection when navigation executes. Returns no focus target, so focus stays. */
	TSharedPtr<SWidget> HandleSelectionNavigation(EUINavigation Direction);
};
