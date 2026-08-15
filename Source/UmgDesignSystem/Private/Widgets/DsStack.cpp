// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsStack.h"

#include "Components/StackBoxSlot.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsStack::UDsStack()
{
	// A layout panel draws nothing and should never eat a click.
	SetVisibilityInternal(ESlateVisibility::SelfHitTestInvisible);
}

TSharedRef<SWidget> UDsStack::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsStack::HandleThemeChanged);
	ApplyDsStyle();
	return Widget;
}

void UDsStack::ApplyDsStyle()
{
	RefreshGaps();
}

void UDsStack::RefreshGaps()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float GapSize = Theme.GetSpace(Gap);
	const bool bVertical = GetOrientation() == Orient_Vertical;

	// The gap goes before every child except the first, so the stack stays
	// flush with its container at both ends - the behaviour "gap" implies, and
	// the reason this is not simply uniform padding on every slot.
	int32 Index = 0;
	for (UPanelSlot* PanelSlot : Slots)
	{
		if (UStackBoxSlot* TypedSlot = Cast<UStackBoxSlot>(PanelSlot))
		{
			const float Leading = Index == 0 ? 0.0f : GapSize;
			TypedSlot->SetPadding(bVertical
				? FMargin(0.0f, Leading, 0.0f, 0.0f)
				: FMargin(Leading, 0.0f, 0.0f, 0.0f));
			++Index;
		}
	}
}

void UDsStack::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsStack::OnSlotAdded(UPanelSlot* InSlot)
{
	Super::OnSlotAdded(InSlot);
	RefreshGaps();
}

void UDsStack::OnSlotRemoved(UPanelSlot* InSlot)
{
	Super::OnSlotRemoved(InSlot);
	RefreshGaps();
}

void UDsStack::SetGap(EDsSpace InGap)
{
	Gap = InGap;
	RefreshGaps();
}

void UDsStack::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsStack::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsStack::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
