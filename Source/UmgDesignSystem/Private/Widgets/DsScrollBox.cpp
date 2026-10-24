// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsScrollBox.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsFocusRing.h"
#include "Slate/SDsScrollBox.h"
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

/**
 * An auto-hiding bar only watches its own hover, so on its own it would
 * reveal only when the pointer finds the (hidden) bar. This wrapper holds
 * the bar's "in use" state while the pointer is anywhere over the scroll
 * region; EndScrolling on leave restamps the idle timer, so the fade-out
 * starts from the moment the pointer exits.
 */
class SDsScrollHoverRegion : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDsScrollHoverRegion) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedPtr<SScrollBar>& InScrollBar, bool bInAutoHide)
	{
		ScrollBar = InScrollBar;
		bAutoHide = bInAutoHide;
		ChildSlot
		[
			InArgs._Content.Widget
		];
	}

	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
		HoldBarVisible(true);
	}

	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
	{
		// The scroll box clears the flag when a wheel scroll settles;
		// re-assert while the pointer is still inside.
		HoldBarVisible(true);
		return SCompoundWidget::OnMouseMove(MyGeometry, MouseEvent);
	}

	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override
	{
		SCompoundWidget::OnMouseLeave(MouseEvent);
		HoldBarVisible(false);
	}

private:
	void HoldBarVisible(bool bVisible)
	{
		if (!bAutoHide)
		{
			return;
		}
		if (TSharedPtr<SScrollBar> Bar = ScrollBar.Pin())
		{
			if (bVisible)
			{
				Bar->BeginScrolling();
			}
			else
			{
				Bar->EndScrolling();
			}
		}
	}

	TWeakPtr<SScrollBar> ScrollBar;
	bool bAutoHide = false;
};

TSharedRef<SWidget> UDsScrollBox::RebuildWidget()
{
	ApplyDsStyle();
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float BarThickness = Theme.ScaleMetric(Theme.Metrics.ScrollBarThickness);

	ThemeBinding.Bind(this, &UDsScrollBox::HandleThemeChanged);

	// An external bar so HideWhenNotInUse (the auto-hide fade) is available;
	// the scroll box suppresses its internal bar when one is provided.
	MyScrollBar = SNew(SScrollBar)
		.Style(&BarStyleStorage)
		.Orientation(Orient_Vertical)
		.HideWhenNotInUse(bAutoHideScrollbar)
		.Thickness(FVector2D(BarThickness, BarThickness));

	MyScrollBox = SNew(SDsScrollBox)
		.Orientation(Orient_Vertical)
		.ExternalScrollbar(MyScrollBar)
		// Slate's default is NoScroll, so tabbing to a control below the fold
		// moves focus without moving the page - the focus chain looks like it
		// stopped dead at whatever was last on screen.
		.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
		.NavigationDestination(EDescendantScrollDestination::IntoView)
		// Land the focused control a space-4 inside the edge rather than flush
		// against it, so there is always a hint of what comes next.
		.NavigationScrollPadding(Theme.GetSpace(EDsSpace::S4));
	MyScrollBox->SetFocusMode(FocusMode);

	if (GetChildrenCount() > 0)
	{
		if (UWidget* Content = GetContentSlot() ? GetContentSlot()->Content : nullptr)
		{
			MyScrollBox->AddSlot()
			[
				Content->TakeWidget()
			];
		}
	}

	// The ring marks the region only while the region itself holds focus; a
	// focused child wears its own.
	MyFocusRing = SNew(SDsFocusRing)
		.FocusFollowsDescendants(false)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				MyScrollBox.ToSharedRef()
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(Theme.BorderRegular, 0.0f, 0.0f, 0.0f)
			[
				MyScrollBar.ToSharedRef()
			]
		];

	ApplyDsStyle();

	return SNew(SDsScrollHoverRegion, MyScrollBar, bAutoHideScrollbar)
		[
			MyFocusRing.ToSharedRef()
		];
}

void UDsScrollBox::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	BarStyleStorage = FDsStyles::MakeScrollBarStyle(Theme);

	if (MyFocusRing.IsValid())
	{
		const FDsFocusRingParams Focus = FDsStyles::MakeFocusRingParams(Theme);
		MyFocusRing->SetRingStyle(Focus.Color, Focus.Width, Focus.Offset, Theme.RadiusMD);
	}

	if (MyScrollBox.IsValid())
	{
		// Reduced motion takes the animation off the scroll rather than the
		// scroll off the focus change.
		const bool bAnimate = Theme.GetMotionMedium() > 0.0f;
		MyScrollBox->SetScrollWhenFocusChanges(bAnimate
			? EScrollWhenFocusChanges::AnimatedScroll
			: EScrollWhenFocusChanges::InstantScroll);
		MyScrollBox->SetAnimateNavigationScroll(bAnimate);
		MyScrollBox->SetNavigationPadding(Theme.GetSpace(EDsSpace::S4));
		MyScrollBox->SetFocusMode(FocusMode);
	}
}

void UDsScrollBox::HandleThemeChanged()
{
	if (MyScrollBar.IsValid())
	{
		// The style is re-filled in place; Slate keeps the same pointer.
		ApplyDsStyle();
	}
}

void UDsScrollBox::ScrollToStart()
{
	if (MyScrollBox.IsValid())
	{
		MyScrollBox->ScrollToStart();
	}
}

void UDsScrollBox::ScrollToEnd()
{
	if (MyScrollBox.IsValid())
	{
		MyScrollBox->ScrollToEnd();
	}
}

void UDsScrollBox::ScrollWidgetIntoView(UWidget* WidgetToFind, bool bAnimate)
{
	if (MyScrollBox.IsValid() && WidgetToFind != nullptr)
	{
		MyScrollBox->ScrollDescendantIntoView(WidgetToFind->GetCachedWidget(), bAnimate,
			EDescendantScrollDestination::TopOrLeft);
	}
}

void UDsScrollBox::OnSlotAdded(UPanelSlot* InSlot)
{
	if (MyScrollBox.IsValid() && InSlot->Content)
	{
		MyScrollBox->ClearChildren();
		MyScrollBox->AddSlot()
		[
			InSlot->Content->TakeWidget()
		];
	}
}

void UDsScrollBox::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyScrollBox.IsValid())
	{
		MyScrollBox->ClearChildren();
	}
}

void UDsScrollBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsScrollBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyScrollBox.Reset();
	MyScrollBar.Reset();
	MyFocusRing.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsScrollBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
