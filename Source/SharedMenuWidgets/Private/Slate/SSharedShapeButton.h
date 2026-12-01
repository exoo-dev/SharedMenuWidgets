// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Input/SButton.h"

/** Immutable 8-bit hit mask, shared by every button using the same mask texture. */
struct FSharedShapeHitMask
{
	int32 Width = 0;
	int32 Height = 0;

	/** One value per pixel, row-major, top row first. */
	TArray<uint8> Values;
};

/**
 * Button that only reacts to the pointer over the interactive part of a hit mask, mapped across its local rectangle.
 * Without a mask it behaves as a normal rectangular button. Keyboard and gamepad input is unaffected.
 *
 * Limitation: Slate hit-tests widgets by rectangle, so transparent areas do not pass input to overlapping siblings
 * underneath; they only stop this button from reacting.
 */
class SSharedShapeButton final : public SButton
{
public:
	/** Hides SButton::Construct to take ownership of hover, which then follows the shape instead of the rectangle. */
	void Construct(const SButton::FArguments& InArgs);

	/** Null restores rectangular behavior. Interactive where the mask value is greater than AlphaThreshold x 255. */
	void SetHitMask(TSharedPtr<const FSharedShapeHitMask> InHitMask, float InAlphaThreshold);

	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;

private:
	/** True inside the local rectangle and, with a mask, over its interactive part. Render transforms are respected. */
	bool IsInteractiveAt(const FGeometry& Geometry, const FVector2f& ScreenSpacePosition) const;

	void UpdateShapeHover(const FGeometry& Geometry, const FPointerEvent& MouseEvent);

	/** Applies a hover change and fires SButton's hover callbacks and sound once per transition. */
	void SetShapeHovered(bool bInHovered);

	TSharedPtr<const FSharedShapeHitMask> HitMask;
	float AlphaThreshold = 0.5f;
	bool bShapeHovered = false;

	/** Set only by Slate enter/leave routing, independently of whether the mask accepts the pointer. */
	bool bPointerInRoutedRegion = false;
	FVector2f LastPointerPosition = FVector2f::ZeroVector;
};
