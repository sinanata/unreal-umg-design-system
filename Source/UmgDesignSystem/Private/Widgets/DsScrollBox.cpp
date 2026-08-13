// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsScrollBox.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/Layout/SScrollBox.h"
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

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsScrollBox::HandleThemeChanged);
	}

	// An external bar so HideWhenNotInUse (the auto-hide fade) is available;
	// the scroll box suppresses its internal bar when one is provided.
	MyScrollBar = SNew(SScrollBar)
		.Style(&BarStyleStorage)
		.Orientation(Orient_Vertical)
		.HideWhenNotInUse(bAutoHideScrollbar)
		.Thickness(FVector2D(8.0f, 8.0f));

	MyScrollBox = SNew(SScrollBox)
		.Orientation(Orient_Vertical)
		.ExternalScrollbar(MyScrollBar);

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

	return SNew(SDsScrollHoverRegion, MyScrollBar, bAutoHideScrollbar)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				MyScrollBox.ToSharedRef()
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2.0f, 0.0f, 0.0f, 0.0f)
			[
				MyScrollBar.ToSharedRef()
			]
		];
}

void UDsScrollBox::ApplyDsStyle()
{
	BarStyleStorage = FDsStyles::MakeScrollBarStyle(*UDsTheme::Resolve(this));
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
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsScrollBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
