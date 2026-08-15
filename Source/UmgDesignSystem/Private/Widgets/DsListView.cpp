// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsListView.h"

#include "Blueprint/WidgetTree.h"
#include "Components/NamedSlot.h"
#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBorder.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

// ---------------------------------------------------------------------------
// UDsListRow
// ---------------------------------------------------------------------------

bool UDsListRow::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}

	// Subclasses build their own tree; if one did not, an empty row still needs
	// a valid root or the list would generate nothing at all.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		WidgetTree->RootWidget = WidgetTree->ConstructWidget<UNamedSlot>(
			UNamedSlot::StaticClass(), TEXT("RowContent"));
	}
	return true;
}

TSharedRef<SWidget> UDsListRow::RebuildWidget()
{
	// The frame wraps whatever the subclass built, so a row author never has
	// to think about the selected or hovered look - only about the contents.
	TSharedRef<SWidget> Content = Super::RebuildWidget();
	MyFrame = SNew(SBorder)
		.BorderImage(&RowBrush)
		[
			Content
		];
	ApplyRowStyle();
	return MyFrame.ToSharedRef();
}

void UDsListRow::NativeConstruct()
{
	Super::NativeConstruct();

	// The frame is the row's own cached Slate widget wrapped by the list; the
	// theme binding lives here so a palette swap repaints pooled rows too.
	ThemeBinding.Bind(this, &UDsListRow::HandleThemeChanged);
	ApplyRowStyle();
}

void UDsListRow::NativeDestruct()
{
	ThemeBinding.Unbind();
	MyFrame.Reset();
	Super::NativeDestruct();
}

void UDsListRow::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	CurrentItem = ListItemObject;
	ApplyRowStyle();
}

void UDsListRow::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserListEntry::NativeOnItemSelectionChanged(bIsSelected);
	bSelected = bIsSelected;
	ApplyRowStyle();
}

void UDsListRow::NativeOnEntryReleased()
{
	IUserListEntry::NativeOnEntryReleased();
	// Rows are recycled: clearing the item here is what stops a pooled row from
	// briefly showing the previous entry's data when it comes back.
	CurrentItem = nullptr;
	bSelected = false;
}

void UDsListRow::ApplyRowStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	RowBrush = FDsStyles::MakeRoundedBrush(
		bSelected ? Theme.Primary.Soft : Theme.Surface,
		Theme.RadiusMD,
		bSelected ? Theme.Primary.Base : Theme.BorderColor,
		Theme.BorderThin);

	if (MyFrame.IsValid())
	{
		MyFrame->SetBorderImage(&RowBrush);
		MyFrame->SetPadding(FMargin(Theme.GetSpace(Inset)));
	}
}

void UDsListRow::HandleThemeChanged()
{
	ApplyRowStyle();
}

// ---------------------------------------------------------------------------
// UDsListView
// ---------------------------------------------------------------------------

UDsListView::UDsListView(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Rows carry their own frame, so the list itself paints nothing.
	SelectionMode = ESelectionMode::Single;
}

TSharedRef<STableViewBase> UDsListView::RebuildListWidget()
{
	// Styles must be written before the base class builds the Slate list -
	// it hands SListView pointers to these very members.
	ApplyDsStyle();
	TSharedRef<STableViewBase> Widget = Super::RebuildListWidget();
	ThemeBinding.Bind(this, &UDsListView::HandleThemeChanged);
	return Widget;
}

void UDsListView::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// Slate reads both of these by pointer from the UListView members, so
	// writing the members in place is the stable-storage requirement met.
	ScrollBarStyle = *FDsStyleCache::GetScrollBarStyle(Theme);
	WidgetStyle.SetBackgroundBrush(FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, 0.0f));

	SetVerticalEntrySpacing(Theme.GetSpace(RowGap));
}

void UDsListView::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsListView::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsListView::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsListView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

// ---------------------------------------------------------------------------
// UDsTileView
// ---------------------------------------------------------------------------

UDsTileView::UDsTileView(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SelectionMode = ESelectionMode::Single;
}

TSharedRef<STableViewBase> UDsTileView::RebuildListWidget()
{
	ApplyDsStyle();
	TSharedRef<STableViewBase> Widget = Super::RebuildListWidget();
	ThemeBinding.Bind(this, &UDsTileView::HandleThemeChanged);
	return Widget;
}

void UDsTileView::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Gap = Theme.GetSpace(TileGap);

	ScrollBarStyle = *FDsStyleCache::GetScrollBarStyle(Theme);
	WidgetStyle.SetBackgroundBrush(FDsStyles::MakeRoundedBrush(FLinearColor::Transparent, 0.0f));

	SetHorizontalEntrySpacing(Gap);
	SetVerticalEntrySpacing(Gap);
}

void UDsTileView::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsTileView::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsTileView::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsTileView::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
