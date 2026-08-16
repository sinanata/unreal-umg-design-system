// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "Components/ContentWidget.h"
#include "Components/Widget.h"
#include "Fonts/SlateFontInfo.h"
#include "Input/DragAndDrop.h"
#include "Styling/SlateBrush.h"
#include "DsDragDrop.generated.h"

class SDsDragChipSlate;
class SDsDropZoneSlate;
class UDsDragChip;
class UDsDropZone;

/**
 * The payload every Ds drag carries. Custom drop targets can accept Ds chips
 * by checking for this operation type. Owns the ghost's visuals so the
 * decorator's brushes outlive the drag.
 *
 * A game drag operation: the ghost is painted inline in the viewport window
 * (an OS cursor-decorator window would composite the pill's transparent
 * corners black in-game), so OnDragged keeps DecoratorPosition on the
 * pointer for the in-window painter.
 */
class UMGDESIGNSYSTEM_API FDsDragDropOp : public FGameDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FDsDragDropOp, FGameDragDropOperation)

	static TSharedRef<FDsDragDropOp> New(UDsDragChip* InSourceChip);

	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
	virtual void OnDragged(const FDragDropEvent& DragDropEvent) override;
	virtual void OnDrop(bool bDropWasHandled, const FPointerEvent& MouseEvent) override;

	FName ItemId;
	TWeakObjectPtr<UDsDragChip> SourceChip;

private:
	// Ghost visuals, resolved from the theme when the drag starts. The
	// decorator is built once so position math and painting share a widget.
	FSlateBrush GhostBrush;
	FSlateBrush GhostIconBrush;
	FSlateFontInfo GhostFont;
	FLinearColor GhostInk = FLinearColor::White;
	FText GhostLabel;
	bool bGhostHasIcon = false;
	TSharedPtr<SWidget> Decorator;
};

/**
 * Drag and drop for a controller, which cannot drag anything.
 *
 * A pointer drag is one continuous gesture; a gamepad has no such thing, so the
 * accessible equivalent is a carry: Accept on a chip picks it up, the d-pad
 * moves between drop zones - which only join the navigation chain while
 * something is in hand, so the route to them is the shortest one that exists -
 * and Accept again puts it down. Back cancels, and so does the chip going away
 * underneath us.
 *
 * The same events fire as a mouse drop, so a project that handled
 * OnItemDropped already handles this.
 *
 * One carry at a time, for one local player: this is a UI gesture, not game
 * state, and two controllers dragging different chips into the same zone is a
 * problem no shipping game has yet asked for.
 */
struct UMGDESIGNSYSTEM_API FDsDragCarry
{
	/** The chip in hand, or null. */
	static UDsDragChip* Get();
	static bool IsCarrying() { return Get() != nullptr; }

	/** Pick a chip up. Replaces anything already in hand. */
	static void Begin(UDsDragChip* Chip);

	/** Put the carried chip down on a zone, firing that zone's drop events. */
	static void DropOn(UDsDropZone* Zone);

	/** Put it back where it came from. */
	static void Cancel();

	/** Fires whenever the carry starts or ends, so zones can restyle. */
	static FSimpleMulticastDelegate OnChanged;

	/** Live zones, so a carry knows where it is allowed to go. */
	static void RegisterZone(UDsDropZone* Zone);
	static void UnregisterZone(UDsDropZone* Zone);

	/**
	 * The zone a direction should move to while carrying, or null when there
	 * are none. Ordered by position, wrapping - with the usual two zones that
	 * makes any direction flip between them.
	 *
	 * Carrying takes navigation over because the chips live *inside* the zones:
	 * from a lifted chip the zone that holds it is an ancestor, and no amount
	 * of geometry will make a directional search land on your own parent.
	 */
	static TSharedPtr<SWidget> NextZoneWidget(const SWidget* From, EUINavigation Direction);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsDragChipEvent, UDsDragChip*, Chip);

/**
 * A draggable item chip (ds-chip + ds-draggable): a 24px pill with an
 * optional 14px icon and a caption-bold label. Picking it up dims the chip
 * and floats a ghost of it on an elevated surface with an accent border;
 * dropping it over a DsDropZone delivers the chip to that zone's event.
 *
 * The default look is the quiet "owned" chip; bAccented wears the soft
 * accent fill for equipped/active items.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsDragChip : public UWidget
{
	GENERATED_BODY()

public:
	/** Payload identity delivered to the drop zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FText Label;

	/** Optional leading icon name from the icon set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon;

	/** Soft accent fill + accent ink, for equipped/active items. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	bool bAccented = false;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsDragChipEvent OnDragStarted;

	/** C++ mirror of OnDragStarted. Fires for a carry as well as a pointer drag. */
	TMulticastDelegate<void(UDsDragChip*)> OnDragStartedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccented(bool bInAccented);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

	/** Called by the Slate chip when a drag gesture is recognized. */
	FReply HandleDragDetected();
	/** Called by the drag operation when the drag ends, however it ends. */
	void HandleDragEnded();

	/** Dim while this chip is out - in a pointer's ghost or in a controller's hand. */
	void SetLiftedVisual(bool bLifted);

	/** Focus this chip, so a drop can leave the user holding what they moved. */
	void FocusChip();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	/** Slate reads these by pointer; members outlive the widget. */
	FSlateBrush ChipBrush;
	FSlateBrush IconBrush;

	TSharedPtr<SDsDragChipSlate> MyChip;
	FDsThemeBinding ThemeBinding;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDsDropZoneEvent,
	UDsDropZone*, Zone, FName, ItemId, UDsDragChip*, Chip);

/**
 * A drop target for Ds drags (ds-drop-zone): a surface panel with a
 * hairline border that washes soft accent while a chip hovers over it.
 * Accepting a drop only fires the event - what happens to the item
 * (reparent, swap, spawn) is the consumer's decision.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsDropZone : public UContentWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsDropZoneEvent OnItemDropped;

	/** C++ mirror of OnItemDropped. */
	TMulticastDelegate<void(UDsDropZone*, FName, UDsDragChip*)> OnItemDroppedNative;

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

	/** Called by the Slate zone when a Ds drag is dropped on it. */
	void HandleDropped(const FDsDragDropOp& Operation);

	/** The same delivery, from a controller's carry rather than a pointer drag. */
	void HandleDropped(FName ItemId, UDsDragChip* Chip);

protected:
	// UPanelWidget interface
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;
	// End UPanelWidget interface

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	/** Slate reads both by pointer; members outlive the widget. */
	FSlateBrush ZoneBrush;
	FSlateBrush ZoneDragOverBrush;

	TSharedPtr<SDsDropZoneSlate> MyZone;
	FDsThemeBinding ThemeBinding;
};
