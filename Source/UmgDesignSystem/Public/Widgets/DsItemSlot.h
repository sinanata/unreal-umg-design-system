// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "DsItemSlot.generated.h"

class SBorder;
class SBox;
class SDsButton;
class SImage;
class STextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDsItemSlotEvent);

/**
 * The inventory square: a rarity-framed cell holding an icon, a stack count,
 * and an empty state.
 *
 * The one widget in this system that is unapologetically for games. Rarity is
 * already a first-class token set - identical in dark and light, because
 * meaning does not change with the lights - and this is where those tokens
 * finally get a component. An empty slot is a real state rather than an absent
 * widget, so a grid keeps its shape whether or not it is full.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsItemSlot : public UWidget
{
	GENERATED_BODY()

public:
	/** Nothing in the slot: the frame stays, the contents do not. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bEmpty = false;

	/** Item art. Falls back to the named icon when unset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	TObjectPtr<UTexture2D> Image;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = TEXT("gem");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsRarity Rarity = EDsRarity::Common;

	/** Values above one show a count in the corner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	int32 Count = 1;

	/** Slot edge in px. Zero derives a square from the large control height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float SlotSize = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bSelected = false;

	/** Announced instead of the artwork, which reads as nothing aloud. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsItemSlotEvent OnClicked;

	/** C++ mirror of OnClicked - the one an inventory grid actually binds. */
	FSimpleMulticastDelegate OnClickedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetItem(UTexture2D* InImage, EDsRarity InRarity, int32 InCount);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetEmpty(bool bInEmpty);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetSelected(bool bInSelected);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();
	FReply HandleClicked();

	FSlateBrush ContentBrush;
	FSlateBrush CountBrush;
	TSharedPtr<const FButtonStyle> SlotStyle;
	/** Built per restyle and handed to the button by pointer. */
	FButtonStyle FrameStyle;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SDsButton> MyButton;
	TSharedPtr<SImage> MyContent;
	TSharedPtr<SBorder> MyCountChip;
	TSharedPtr<STextBlock> MyCountText;

	FDsThemeBinding ThemeBinding;
};
