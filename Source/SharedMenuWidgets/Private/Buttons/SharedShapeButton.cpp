// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Buttons/SharedShapeButton.h"

#include "Components/ButtonSlot.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "SharedMenuWidgetsLog.h"
#include "Slate/SSharedShapeButton.h"
#include "UObject/ObjectKey.h"

#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedShapeButton)

#define LOCTEXT_NAMESPACE "SharedShapeButton"

namespace SharedShapeButtonPrivate
{
	struct FCachedHitMask
	{
		TWeakObjectPtr<const UTexture2D> Texture;

		/** Retained for reliable identity comparison; released with the cache entry after its last button releases the mask. */
		FSharedImageConstRef Source;

		/** Null when the texture cannot be used, so the warning is logged once per texture state. */
		TSharedPtr<const FSharedShapeHitMask> Mask;
	};

	/** Masks shared by every button using the same texture. Game thread only. */
	TArray<FCachedHitMask> HitMaskCache;

	/** Oversized masks already reported. Pruning rebuilds masks, so the cache alone would repeat the warning. */
	TSet<FObjectKey> OversizedMaskWarnings;

	void PruneUnusedHitMasks()
	{
		HitMaskCache.RemoveAllSwap([](const FCachedHitMask& Entry)
		{
			return !Entry.Texture.IsValid() || (Entry.Mask.IsValid() && Entry.Mask.IsUnique());
		});
	}

	TSharedPtr<const FSharedShapeHitMask> BuildHitMask(const UTexture2D& Texture, const FImage& Image)
	{
		// Only the first slice is used; a texture array or volume would carry more.
		const int64 NumPixels = static_cast<int64>(Image.SizeX) * Image.SizeY;
		if (Image.SizeX <= 0 || Image.SizeY <= 0 || NumPixels > MAX_int32)
		{
			UE_LOG(LogSharedMenuWidgets, Warning, TEXT("Hit mask '%s' has an empty or oversized CPU copy. Using rectangular hit testing."), *Texture.GetPathName());
			return nullptr;
		}

		// Alpha when the format has it, otherwise the single channel. Converting to 8 bits keeps one rule for every format.
		const bool bUseAlpha = ERawImageFormat::HasAlphaChannel(Image.Format);
		if (!bUseAlpha && ERawImageFormat::NumChannels(Image.Format) != 1)
		{
			UE_LOG(LogSharedMenuWidgets, Warning, TEXT("Hit mask '%s' uses an unsupported format: use a format with alpha, or a single-channel one. Using rectangular hit testing."), *Texture.GetPathName());
			return nullptr;
		}

		FImage Converted;
		Image.CopyTo(Converted, bUseAlpha ? ERawImageFormat::BGRA8 : ERawImageFormat::G8, bUseAlpha ? EGammaSpace::Linear : Image.GammaSpace);

		const TSharedRef<FSharedShapeHitMask> Mask = MakeShared<FSharedShapeHitMask>();
		Mask->Width = Image.SizeX;
		Mask->Height = Image.SizeY;

		const int32 PixelCount = static_cast<int32>(NumPixels);
		Mask->Values.SetNumUninitialized(PixelCount);

		if (bUseAlpha)
		{
			const TArrayView64<FColor> Pixels = Converted.AsBGRA8();
			for (int32 Index = 0; Index < PixelCount; ++Index)
			{
				Mask->Values[Index] = Pixels[Index].A;
			}
		}
		else
		{
			FMemory::Memcpy(Mask->Values.GetData(), Converted.AsG8().GetData(), PixelCount);
		}

		return Mask;
	}

	TSharedPtr<const FSharedShapeHitMask> ResolveHitMask(const UTexture2D* Texture)
	{
		if (!Texture)
		{
			return nullptr;
		}

		HitMaskCache.RemoveAllSwap([](const FCachedHitMask& Entry) { return !Entry.Texture.IsValid(); });

		// Use the engine's platform CPU copy, not editor-only source pixels or compressed GPU mip data.
		const FSharedImageConstRef Source = Texture->GetCPUCopy();

		FCachedHitMask* Entry = HitMaskCache.FindByPredicate([Texture](const FCachedHitMask& Cached) { return Cached.Texture.Get() == Texture; });
		if (Entry && Entry->Source == Source)
		{
			return Entry->Mask;
		}

		if (!Entry)
		{
			Entry = &HitMaskCache.AddDefaulted_GetRef();
			Entry->Texture = Texture;
		}

		Entry->Source = Source;
		Entry->Mask = nullptr;

		if (!Source.IsValid())
		{
			UE_LOG(LogSharedMenuWidgets, Warning, TEXT("Hit mask '%s' has no CPU copy: use a dedicated mask texture with Availability = CPU, separate from the visual texture. Using rectangular hit testing."), *Texture->GetPathName());
			return nullptr;
		}

		Entry->Mask = BuildHitMask(*Texture, *Source);
		const bool bOversized = Source->SizeX > 256 || Source->SizeY > 256;
		bool bAlreadyWarned = false;
		if (bOversized)
		{
			OversizedMaskWarnings.Add(FObjectKey(Texture), &bAlreadyWarned);
		}

		if (bOversized && !bAlreadyWarned)
		{
			UE_LOG(LogSharedMenuWidgets, Warning, TEXT("Hit mask '%s' is %dx%d. Prefer a dedicated 64x64 or 128x128 mask: the cache retains its CPU image and an additional byte per pixel."), *Texture->GetPathName(), Source->SizeX, Source->SizeY);
		}
		return Entry->Mask;
	}
}

USharedShapeButton::USharedShapeButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITOR
	if (GIsEditor && !HasAnyFlags(RF_ClassDefaultObject))
	{
		ObjectPropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &USharedShapeButton::HandleObjectPropertyChanged);
		AssetPostCompileHandle = FAssetCompilingManager::Get().OnAssetPostCompileEvent().AddUObject(this, &USharedShapeButton::HandleAssetsPostCompile);
	}
#endif
}

TSharedRef<SWidget> USharedShapeButton::RebuildWidget()
{
	// Same construction as UButton, with the shape-aware Slate button.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	MyShapeButton = SNew(SSharedShapeButton)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, SlateHandleClicked))
		.OnPressed(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandlePressed))
		.OnReleased(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleReleased))
		.OnHovered_UObject(this, &ThisClass::SlateHandleHovered)
		.OnUnhovered_UObject(this, &ThisClass::SlateHandleUnhovered)
		.OnReceivedFocus_UObject(this, &ThisClass::SlateHandleOnReceivedFocus)
		.OnLostFocus_UObject(this, &ThisClass::SlateHandleOnLostFocus)
		.OnSlateButtonDragDetected(BIND_UOBJECT_DELEGATE(FOnDragDetected, SlateHandleDragDetected))
		.OnSlateButtonDragEnter(BIND_UOBJECT_DELEGATE(FOnDragEnter, SlateHandleDragEnter))
		.OnSlateButtonDragLeave(BIND_UOBJECT_DELEGATE(FOnDragLeave, SlateHandleDragLeave))
		.OnSlateButtonDragOver(BIND_UOBJECT_DELEGATE(FOnDragOver, SlateHandleDragOver))
		.OnSlateButtonDrop(BIND_UOBJECT_DELEGATE(FOnDrop, SlateHandleDrop))
		.ButtonStyle(&WidgetStyle)
		.ClickMethod(ClickMethod)
		.TouchMethod(TouchMethod)
		.PressMethod(PressMethod)
		.IsFocusable(IsFocusable)
		.AllowDragDrop(bAllowDragDrop);
PRAGMA_ENABLE_DEPRECATION_WARNINGS

	MyButton = MyShapeButton;

	if (GetChildrenCount() > 0)
	{
		Cast<UButtonSlot>(GetContentSlot())->BuildSlot(MyButton.ToSharedRef());
	}

	return MyButton.ToSharedRef();
}

void USharedShapeButton::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyHitMask();
}

void USharedShapeButton::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyShapeButton.Reset();
	SharedShapeButtonPrivate::PruneUnusedHitMasks();
}

void USharedShapeButton::BeginDestroy()
{
#if WITH_EDITOR
	if (AssetPostCompileHandle.IsValid())
	{
		FAssetCompilingManager::Get().OnAssetPostCompileEvent().Remove(AssetPostCompileHandle);
		AssetPostCompileHandle.Reset();
	}

	if (ObjectPropertyChangedHandle.IsValid())
	{
		FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(ObjectPropertyChangedHandle);
		ObjectPropertyChangedHandle.Reset();
	}
#endif

	Super::BeginDestroy();
}

void USharedShapeButton::SetHitMaskTexture(UTexture2D* InHitMaskTexture)
{
	HitMaskTexture = InHitMaskTexture;
	ApplyHitMask();
}

void USharedShapeButton::SetHitMaskThreshold(const float InHitMaskThreshold)
{
	HitMaskThreshold = FMath::Clamp(InHitMaskThreshold, 0.0f, 1.0f);
	ApplyHitMask();
}

void USharedShapeButton::ApplyHitMask()
{
#if WITH_EDITOR
	// GetCPUCopy may finish texture compilation and synchronously broadcast its completion.
	if (bApplyingHitMask)
	{
		return;
	}
	TGuardValue<bool> ApplyingHitMaskGuard(bApplyingHitMask, true);
#endif

	if (MyShapeButton.IsValid())
	{
		// The Slate widget keeps only plain mask data; the texture reference stays on this UObject.
		MyShapeButton->SetHitMask(SharedShapeButtonPrivate::ResolveHitMask(HitMaskTexture), HitMaskThreshold);
		SharedShapeButtonPrivate::PruneUnusedHitMasks();
	}
}

#if WITH_EDITOR

const FText USharedShapeButton::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Shared Framework");
}

void USharedShapeButton::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent)
{
	// The cache compares CPU copies, so only an actual rebuild of the texture rebuilds the mask.
	if (Object && Object == HitMaskTexture)
	{
		ApplyHitMask();
	}
}

void USharedShapeButton::HandleAssetsPostCompile(const TArray<FAssetCompileData>& Assets)
{
	for (const FAssetCompileData& Asset : Assets)
	{
		if (Asset.Asset.Get() == HitMaskTexture && HitMaskTexture)
		{
			ApplyHitMask();
			break;
		}
	}
}

#endif // WITH_EDITOR

#undef LOCTEXT_NAMESPACE
