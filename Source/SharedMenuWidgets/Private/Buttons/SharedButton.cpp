// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Buttons/SharedButton.h"

#include "Components/Button.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "HAL/PlatformTime.h"
#include "Input/NavigationReply.h"
#include "Text/SharedTextBlock.h"
#include "Widgets/SWidget.h"

#if WITH_EDITOR
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedButton)

void USharedButton::NativePreConstruct()
{
	Super::NativePreConstruct();

	ApplyButtonLabel();

	UpdateAllStates(true);
}

void USharedButton::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button)
	{
		if (Button->GetIsFocusable())
		{
			SetDesiredFocusWidget(Button);
		}

		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnClicked.AddDynamic(this, &ThisClass::HandleButtonClicked);

		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnHovered.AddDynamic(this, &ThisClass::HandleButtonHovered);

		Button->OnUnhovered.RemoveDynamic(this, &ThisClass::HandleButtonUnhovered);
		Button->OnUnhovered.AddDynamic(this, &ThisClass::HandleButtonUnhovered);

		Button->OnPressed.RemoveDynamic(this, &ThisClass::HandleButtonPressed);
		Button->OnPressed.AddDynamic(this, &ThisClass::HandleButtonPressed);

		Button->OnReleased.RemoveDynamic(this, &ThisClass::HandleButtonReleased);
		Button->OnReleased.AddDynamic(this, &ThisClass::HandleButtonReleased);
	}

	ApplyButtonLabel();

	UpdateAllStates(true);
}

void USharedButton::NativeDestruct()
{
	if (Button)
	{
		Button->OnClicked.RemoveDynamic(this, &ThisClass::HandleButtonClicked);
		Button->OnHovered.RemoveDynamic(this, &ThisClass::HandleButtonHovered);
		Button->OnUnhovered.RemoveDynamic(this, &ThisClass::HandleButtonUnhovered);
		Button->OnPressed.RemoveDynamic(this, &ThisClass::HandleButtonPressed);
		Button->OnReleased.RemoveDynamic(this, &ThisClass::HandleButtonReleased);
	}

	// Cancel specialized press work without invoking Blueprint appearance during teardown.
	if (bIsPressed)
	{
		bIsPressed = false;
		EndHoldOnRelease(false);
		NativeOnButtonReleased();
	}

	// A hold can outlive its press when the pointer left; it must not keep ticking after removal.
	CancelHold(false);

	bIsFocused = false;
	bIsHighlighted = false;

	Super::NativeDestruct();
}

void USharedButton::NativeOnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	// Slate notifies the focus path before it stores the new focus, so the changing user's live focus is still the old
	// one here; the new path is the truth for that user until the focus-path callbacks below have run.
	const TSharedPtr<SWidget> ButtonWidget = Button ? Button->GetCachedWidget() : nullptr;
	FocusChangingUserIndex = static_cast<int32>(InFocusEvent.GetUser());
	bFocusChangingToButton = ButtonWidget.IsValid() && NewWidgetPath.IsValid() && NewWidgetPath.GetLastWidget() == ButtonWidget;

	Super::NativeOnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);

	FocusChangingUserIndex = INDEX_NONE;
	bFocusChangingToButton = false;
}

bool USharedButton::IsButtonDirectlyFocused() const
{
	const TSharedPtr<SWidget> ButtonWidget = Button ? Button->GetCachedWidget() : nullptr;
	if (!ButtonWidget.IsValid() || !FSlateApplication::IsInitialized())
	{
		return false;
	}

	bool bFocused = false;
	FSlateApplication::Get().ForEachUser([this, &ButtonWidget, &bFocused](FSlateUser& User)
	{
		bFocused |= User.GetUserIndex() == FocusChangingUserIndex ? bFocusChangingToButton : User.HasFocus(ButtonWidget).IsSet();
	});
	return bFocused;
}

void USharedButton::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	UpdateAllStates(false);
}

void USharedButton::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	UpdateAllStates(false);
}

void USharedButton::SetIsEnabled(const bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);
	UpdateAllStates(false);
}

void USharedButton::SetButtonLabel(const FText& InLabel)
{
	ButtonLabel = InLabel;
	ApplyButtonLabel();
}

void USharedButton::ApplyButtonLabel()
{
	if (ButtonText)
	{
		ButtonText->SetText(ButtonLabel);
	}
}

#if WITH_EDITOR

void USharedButton::PostCDOCompiled(const FPostCDOCompiledContext& Context)
{
	Super::PostCDOCompiled(Context);

	if (Context.bIsSkeletonOnly)
	{
		return;
	}

	// A child Blueprint without its own designer tree uses its parent's.
	const UWidgetBlueprintGeneratedClass* WidgetClass = Cast<UWidgetBlueprintGeneratedClass>(GetClass());
	const UWidgetBlueprintGeneratedClass* TreeOwner = WidgetClass ? WidgetClass->FindWidgetTreeOwningClass() : nullptr;
	const UWidgetTree* Tree = TreeOwner ? TreeOwner->GetWidgetTreeArchetype() : nullptr;

	// Unknown trees keep the properties visible rather than hiding something a designer needs.
	bHasButtonText = !Tree || Cast<USharedTextBlock>(Tree->FindWidget(GET_MEMBER_NAME_CHECKED(USharedButton, ButtonText))) != nullptr;
}

#endif // WITH_EDITOR

void USharedButton::SetInternalButtonFocusable(const bool bInIsFocusable) const
{
	if (!Button)
	{
		return;
	}

	// UButton focusability is a construction-time property in UE 5.8.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	Button->IsFocusable = bInIsFocusable;
PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

void USharedButton::SetSelected(const bool bInSelected)
{
	if (bIsSelected == bInSelected)
	{
		return;
	}

	bIsSelected = bInSelected;
	HandleSelectionChanged(bIsSelected);
	OnSelectionChanged.Broadcast(bIsSelected);

	UpdateAllStates(true);
}

void USharedButton::UpdateAllStates(const bool bForceAppearanceUpdate)
{
	bool bStateChanged = false;

	const bool bButtonHasDirectFocus = IsButtonDirectlyFocused();
	if (bIsFocused != bButtonHasDirectFocus)
	{
		bIsFocused = bButtonHasDirectFocus;
		if (bIsFocused)
		{
			OnFocused.Broadcast();
		}
		else
		{
			OnUnfocused.Broadcast();
		}
	}

	const bool bButtonHovered = Button && Button->IsHovered();
	const bool bShouldBeHighlighted = GetIsEnabled() && (bButtonHovered || bButtonHasDirectFocus);

	if (bIsHighlighted != bShouldBeHighlighted)
	{
		bIsHighlighted = bShouldBeHighlighted;
		OnHighlightChanged.Broadcast(bIsHighlighted);
		bStateChanged = true;
	}

	const bool bCurrentEnabled = GetIsEnabled();
	if (bLastCachedEnabled != bCurrentEnabled)
	{
		bLastCachedEnabled = bCurrentEnabled;
		OnEnabledChanged.Broadcast(bCurrentEnabled);
		bStateChanged = true;

		if (!bCurrentEnabled && bIsPressed)
		{
			bIsPressed = false;
			OnPressedChanged.Broadcast(false);
			EndHoldOnRelease(true);
			NativeOnButtonReleased();
		}
	}

	if (bStateChanged || bForceAppearanceUpdate)
	{
		OnAppearanceStateChanged(bIsHighlighted, bIsPressed, bIsSelected, bCurrentEnabled);
	}
}

void USharedButton::HandleButtonClicked()
{
	// A press that started as a hold only activates by completing. Its release click is ignored even if hold mode
	// was turned off since, e.g. by an OnHoldCompleted listener, which would otherwise activate a second time.
	if (bSuppressNextClick)
	{
		bSuppressNextClick = false;
		return;
	}

	Activate();
}

void USharedButton::Activate()
{
	NativeOnClicked.Broadcast(this);
	OnClicked.Broadcast();
}

void USharedButton::HandleButtonHovered()
{
	UpdateAllStates(false);
}

void USharedButton::HandleButtonUnhovered()
{
	// Keyboard and gamepad holds ignore where the mouse is.
	if (bHoldFromPointer && bCancelHoldOnPointerLeave && IsHolding())
	{
		CancelHold(true);
	}

	UpdateAllStates(false);
}

FReply USharedButton::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Preview events reach this wrapper before the inner button presses, which is the only place the input is known.
	PendingPressSource = InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ? ESharedButtonPressSource::LeftMouse : ESharedButtonPressSource::Other;
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply USharedButton::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat())
	{
		// Any key Slate maps to Accept, the same keys that press the inner button: Enter and Space on keyboard, the
		// bottom face button (A, Cross) on gamepad, swapped on platforms that swap it.
		const bool bAccept = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept;
		PendingPressSource = bAccept ? ESharedButtonPressSource::Accept : ESharedButtonPressSource::Other;
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FNavigationReply USharedButton::NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	if (bSelectWithHorizontalNavigation && GetIsEnabled() && (Direction == EUINavigation::Left || Direction == EUINavigation::Right))
	{
		// Defer the selection change until navigation executes, as navigation replies can also be queried.
		return FNavigationReply::Custom(FNavigationDelegate::CreateUObject(this, &ThisClass::HandleSelectionNavigation));
	}

	return Super::NativeOnNavigation(InGeometry, InNavigationEvent, InDefaultReply);
}

TSharedPtr<SWidget> USharedButton::HandleSelectionNavigation(const EUINavigation Direction)
{
	// Clamped like USharedToggleButtons: Left deselects, Right selects.
	if (GetIsEnabled() && (Direction == EUINavigation::Left || Direction == EUINavigation::Right))
	{
		SetSelected(Direction == EUINavigation::Right);
	}

	// No new focus target, including when the selection is already at that end.
	return nullptr;
}

void USharedButton::HandleButtonPressed()
{
	if (bIsPressed || !GetIsEnabled())
	{
		return;
	}

	// A double-click presses without a preview event; a held left mouse button then identifies the pointer.
	ESharedButtonPressSource PressSource = PendingPressSource;
	if (PressSource == ESharedButtonPressSource::None && FSlateApplication::IsInitialized()
		&& FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton))
	{
		PressSource = ESharedButtonPressSource::LeftMouse;
	}
	PendingPressSource = ESharedButtonPressSource::None;

	// Bookkeeping first, so callbacks below see a consistent press. A hold press never activates through its
	// release click; a left mouse or Accept press starts the hold, and only the mouse is subject to pointer leave.
	bIsPressed = true;
	bSuppressNextClick = bRequiresHold;
	const bool bStartsHold = bRequiresHold && (PressSource == ESharedButtonPressSource::LeftMouse || PressSource == ESharedButtonPressSource::Accept);
	if (bStartsHold)
	{
		bHoldFromPointer = PressSource == ESharedButtonPressSource::LeftMouse;
		StartHold();
	}

	// Before any broadcast, so every release path that follows is paired with this press.
	NativeOnButtonPressed();

	// The hook, and the listeners below, may disable or remove the button; those paths end the press and its hold.
	// Hiding an ancestor leaves the press active and cancels the hold on its first tick.
	if (!bIsPressed)
	{
		return;
	}

	OnPressedChanged.Broadcast(true);
	if (!bIsPressed)
	{
		return;
	}

	if (bStartsHold && IsHolding())
	{
		OnHoldProgress.Broadcast(HoldProgress);
		if (!bIsPressed)
		{
			return;
		}
	}

	UpdateAllStates(true);
}

void USharedButton::HandleButtonReleased()
{
	// Slate also releases the interaction surface on focus loss and mouse-capture loss.
	if (bIsPressed)
	{
		bIsPressed = false;
		OnPressedChanged.Broadcast(false);
		EndHoldOnRelease(true);
		NativeOnButtonReleased();
		UpdateAllStates(true);
	}
}

void USharedButton::SetRequiresHold(const bool bInRequiresHold)
{
	if (bRequiresHold == bInRequiresHold)
	{
		return;
	}

	bRequiresHold = bInRequiresHold;
	if (!bRequiresHold)
	{
		CancelHold(true);
	}
}

void USharedButton::SetHoldDuration(const float InHoldDuration)
{
	// An active hold keeps ActiveHoldDuration, so changing this mid-hold only affects the next hold.
	HoldDuration = FMath::Max(0.05f, InHoldDuration);
}

void USharedButton::StartHold()
{
	CancelHold(false);

	++HoldSerial;
	ActiveHoldDuration = FMath::Max(0.05f, HoldDuration);
	HoldStartTime = FPlatformTime::Seconds();
	HoldProgress = 0.0f;

	// The core ticker runs only while held and keeps running while menus pause the game. The caller broadcasts the
	// initial progress once the press itself has been announced.
	HoldTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickHold));
}

bool USharedButton::IsButtonInteractable() const
{
	if (!GetIsEnabled() || !Button)
	{
		return false;
	}

	// Attached: a cached Slate widget can outlive its removal from the screen.
	const TSharedPtr<SWidget> ButtonWidget = Button->GetCachedWidget();
	if (!ButtonWidget.IsValid() || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().FindWidgetWindow(ButtonWidget.ToSharedRef()).IsValid())
	{
		return false;
	}

	// Effective state: a disabled or hidden ancestor blocks the button even though its own flags are unchanged.
	for (TSharedPtr<SWidget> Widget = ButtonWidget; Widget.IsValid(); Widget = Widget->GetParentWidget())
	{
		if (!Widget->IsEnabled() || !Widget->GetVisibility().IsVisible())
		{
			return false;
		}
	}

	return true;
}

bool USharedButton::IsHoldInteractionValid() const
{
	if (!bIsPressed || !Button || !Button->IsPressed() || !IsButtonInteractable())
	{
		return false;
	}

	// Checked every tick as well as on unhover, in case Slate reports no unhover while the mouse is captured.
	return !(bHoldFromPointer && bCancelHoldOnPointerLeave && !Button->IsHovered());
}

bool USharedButton::TickHold(float /*DeltaTime*/)
{
	if (!IsHoldInteractionValid())
	{
		CancelHold(true);
		return false;
	}

	// Elapsed time from the press itself: the first tick's delta can include time from before the press.
	HoldProgress = FMath::Clamp(static_cast<float>((FPlatformTime::Seconds() - HoldStartTime) / ActiveHoldDuration), 0.0f, 1.0f);

	const uint32 TickedHoldSerial = HoldSerial;
	OnHoldProgress.Broadcast(HoldProgress);

	// A progress listener may have cancelled or restarted the hold; this tick then belongs to a hold that is over.
	if (HoldSerial != TickedHoldSerial || !IsHolding())
	{
		return false;
	}

	// A listener may also have disabled or hidden an ancestor without touching the hold itself.
	if (!IsHoldInteractionValid())
	{
		CancelHold(true);
		return false;
	}

	if (HoldProgress < 1.0f)
	{
		return true;
	}

	// Returning false removes this ticker; the handle is reset first so IsHolding is already false for listeners.
	HoldTickerHandle.Reset();
	++HoldSerial;
	OnHoldCompleted.Broadcast();

	// A completion listener may have disabled, hidden or removed the button; it then no longer activates.
	if (IsButtonInteractable())
	{
		Activate();
	}
	return false;
}

void USharedButton::CancelHold(const bool bBroadcast)
{
	if (!IsHolding())
	{
		return;
	}

	FTSTicker::GetCoreTicker().RemoveTicker(HoldTickerHandle);
	HoldTickerHandle.Reset();
	++HoldSerial;
	HoldProgress = 0.0f;

	if (bBroadcast)
	{
		OnHoldCancelled.Broadcast();
		OnHoldProgress.Broadcast(HoldProgress);
	}
}

void USharedButton::EndHoldOnRelease(const bool bBroadcast)
{
	if (IsHolding())
	{
		CancelHold(bBroadcast);
		return;
	}

	// A completed hold stays full until release, then resets without a cancellation.
	if (HoldProgress > 0.0f)
	{
		HoldProgress = 0.0f;
		if (bBroadcast)
		{
			OnHoldProgress.Broadcast(HoldProgress);
		}
	}
}
