// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Slate/SSharedShapeButton.h"

void SSharedShapeButton::Construct(const SButton::FArguments& InArgs)
{
	SButton::Construct(InArgs);

	// SButton only disables ticking when the type is exactly SButton; nothing here needs a tick.
	SetCanTick(false);

	// Owning the hover attribute stops SWidget's enter/leave from setting it, so it can follow the shape.
	SetHover(TAttribute<bool>(false));
}

void SSharedShapeButton::SetHitMask(TSharedPtr<const FSharedShapeHitMask> InHitMask, const float InAlphaThreshold)
{
	HitMask = MoveTemp(InHitMask);
	AlphaThreshold = FMath::Clamp(InAlphaThreshold, 0.0f, 1.0f);

	// Geometry alone cannot establish hover: another widget may cover this button.
	SetShapeHovered(bPointerInRoutedRegion && IsInteractiveAt(GetTickSpaceGeometry(), LastPointerPosition));
}

bool SSharedShapeButton::IsInteractiveAt(const FGeometry& Geometry, const FVector2f& ScreenSpacePosition) const
{
	const FVector2f LocalSize = Geometry.GetLocalSize();
	if (LocalSize.X <= 0.0f || LocalSize.Y <= 0.0f)
	{
		return false;
	}

	// AbsoluteToLocal undoes layout scale and render transforms, so the mask follows the button as drawn.
	const FVector2f LocalPosition = Geometry.AbsoluteToLocal(ScreenSpacePosition);
	if (LocalPosition.X < 0.0f || LocalPosition.Y < 0.0f || LocalPosition.X >= LocalSize.X || LocalPosition.Y >= LocalSize.Y)
	{
		return false;
	}

	if (!HitMask.IsValid())
	{
		return true;
	}

	const int32 PixelX = FMath::Clamp(FMath::FloorToInt32(LocalPosition.X / LocalSize.X * HitMask->Width), 0, HitMask->Width - 1);
	const int32 PixelY = FMath::Clamp(FMath::FloorToInt32(LocalPosition.Y / LocalSize.Y * HitMask->Height), 0, HitMask->Height - 1);
	return HitMask->Values[PixelY * HitMask->Width + PixelX] > AlphaThreshold * 255.0f;
}

void SSharedShapeButton::UpdateShapeHover(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	LastPointerPosition = MouseEvent.GetScreenSpacePosition();
	SetShapeHovered(bPointerInRoutedRegion && IsInteractiveAt(Geometry, LastPointerPosition));
}

void SSharedShapeButton::SetShapeHovered(const bool bInHovered)
{
	if (bShapeHovered == bInHovered)
	{
		return;
	}

	bShapeHovered = bInHovered;

	// Assigning the attribute runs SButton's hover update (border image, foreground); the callbacks follow once.
	SetHover(TAttribute<bool>(bShapeHovered));
	ExecuteHoverStateChanged(true);
}

void SSharedShapeButton::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// Hover is owned here, so the base only forwards to metadata handlers; it sees no hover change of its own.
	SButton::OnMouseEnter(MyGeometry, MouseEvent);
	bPointerInRoutedRegion = true;
	UpdateShapeHover(MyGeometry, MouseEvent);
}

void SSharedShapeButton::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	// The base still releases click-on-down and precise-tap presses, which never capture the pointer.
	SButton::OnMouseLeave(MouseEvent);
	bPointerInRoutedRegion = false;
	LastPointerPosition = MouseEvent.GetScreenSpacePosition();
	SetShapeHovered(false);
}

FReply SSharedShapeButton::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// While pressed the button holds mouse capture and keeps receiving moves outside its rectangle, so hover also
	// drops there, which is what cancels a pointer hold in USharedButton.
	UpdateShapeHover(MyGeometry, MouseEvent);
	return SButton::OnMouseMove(MyGeometry, MouseEvent);
}

FReply SSharedShapeButton::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	UpdateShapeHover(MyGeometry, MouseEvent);

	// A transparent area does not press, click on mouse-down or capture the pointer.
	if (HitMask.IsValid() && !bShapeHovered)
	{
		return FReply::Unhandled();
	}

	return SButton::OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SSharedShapeButton::OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent)
{
	UpdateShapeHover(InMyGeometry, InMouseEvent);
	if (HitMask.IsValid() && !bShapeHovered)
	{
		return FReply::Unhandled();
	}

	// The base treats an unhandled double-click as a press, which goes through OnMouseButtonDown above.
	return SButton::OnMouseButtonDoubleClick(InMyGeometry, InMouseEvent);
}

FReply SSharedShapeButton::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	UpdateShapeHover(MyGeometry, MouseEvent);

	const bool bClickPointer = MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || MouseEvent.IsTouchEvent();
	if (HitMask.IsValid() && !bShapeHovered && bClickPointer)
	{
		// The base would also click a touch release anywhere in the rectangle. Outside the shape the press only ends:
		// no click, and capture is released so neither Slate nor USharedButton stays pressed.
		if (!IsPressed() && !HasMouseCapture())
		{
			return FReply::Unhandled();
		}

		Release();
		FReply Reply = FReply::Handled();
		if (HasMouseCapture())
		{
			Reply.ReleaseMouseCapture();
		}
		return Reply;
	}

	return SButton::OnMouseButtonUp(MyGeometry, MouseEvent);
}
