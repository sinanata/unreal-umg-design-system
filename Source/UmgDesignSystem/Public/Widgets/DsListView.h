// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Components/ListView.h"
#include "Components/TileView.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Widgets/Views/STableViewBase.h"
#include "DsListView.generated.h"

class SBorder;

/**
 * The base class for a row inside a DsListView or DsTileView.
 *
 * Derive from this, build your row's contents in C++ or in a Widget Blueprint,
 * and override NativeOnListItemObjectSet to bind your data. The frame - the
 * surface fill, the hairline, the hover wash, the selected accent, the focus
 * ring - is handled here and follows the theme, so a hundred rows do not each
 * carry their own idea of what "selected" looks like.
 *
 * Rows are recycled by the list, which is the entire point: an inventory of
 * ten thousand items builds a couple of dozen widgets. Because they are
 * recycled, do not cache per-item state on the row without clearing it in
 * NativeOnEntryReleased.
 */
UCLASS(Abstract)
class UMGDESIGNSYSTEM_API UDsListRow : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	/** Inset around the row's content, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace Inset = EDsSpace::S3;

	/** The item this row is currently showing, or null while pooled. */
	UFUNCTION(BlueprintPure, Category = "Design System")
	UObject* GetListItem() const { return CurrentItem; }

	virtual bool Initialize() override;

	// IUserListEntry
	virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;
	virtual void NativeOnEntryReleased() override;
	// IUserObjectListEntry
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

protected:
	/** Wraps the row content in the themed frame. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Repaint the frame for the current selection and theme. */
	void ApplyRowStyle();

private:
	void HandleThemeChanged();

	UPROPERTY(Transient)
	TObjectPtr<UObject> CurrentItem;

	bool bSelected = false;

	FSlateBrush RowBrush;
	TSharedPtr<SBorder> MyFrame;
	FDsThemeBinding ThemeBinding;
};

/**
 * A virtualized vertical list wearing the design system.
 *
 * Virtualization is the reason this exists rather than a DsStack in a
 * DsScrollBox: a list only builds widgets for the rows on screen, so an
 * inventory, a leaderboard, or a long settings page costs the same as a short
 * one. Without it, those three screens are simply not buildable at scale, which
 * is why "no list" was a hard gap rather than a missing nicety.
 *
 * Set EntryWidgetClass to a UDsListRow subclass.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsListView : public UListView
{
	GENERATED_BODY()

public:
	UDsListView(const FObjectInitializer& ObjectInitializer);

	/** Gap between rows, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace RowGap = EDsSpace::S2;

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	/**
	 * UListViewBase::RebuildWidget is final, so the theme hook goes on the
	 * list-widget rebuild the base class calls into instead.
	 */
	virtual TSharedRef<STableViewBase> RebuildListWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	FDsThemeBinding ThemeBinding;
};

/**
 * A virtualized wrapping grid wearing the design system - the tile form of
 * DsListView, for inventories and item pickers.
 *
 * Set EntryWidgetClass to a UDsListRow subclass, and EntryHeight/EntryWidth to
 * the cell size; DsItemSlot is the obvious thing to put inside one.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsTileView : public UTileView
{
	GENERATED_BODY()

public:
	UDsTileView(const FObjectInitializer& ObjectInitializer);

	/** Gap between tiles, from the spacing scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSpace TileGap = EDsSpace::S2;

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<STableViewBase> RebuildListWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	FDsThemeBinding ThemeBinding;
};
