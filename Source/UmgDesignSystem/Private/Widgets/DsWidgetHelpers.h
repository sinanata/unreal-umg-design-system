// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

/**
 * Shared construction helpers for the composed Ds widgets (stepper,
 * pagination, breadcrumb, accordion, modal, toast).
 *
 * These widgets are built from raw Slate rather than from other Ds UMG
 * widgets, because a UWidget needs a WidgetTree to own it and these are leaves
 * of the UMG hierarchy, not panels. That means each one re-does the same four
 * lines of "themed square button" - hence this header.
 *
 * A named namespace, not an anonymous one: unity builds merge these
 * translation units, and duplicate anonymous symbols across them would be an
 * ODR problem waiting to happen.
 */
namespace DsWidgetHelpers
{
	/** A square icon button sized to a control-height preset. */
	struct FIconButton
	{
		TSharedPtr<SDsButton> Button;
		TSharedPtr<SImage> Icon;
		TSharedPtr<SBox> Box;

		/** Style storage; Slate retains the pointer. */
		TSharedPtr<const FButtonStyle> Style;
		FSlateBrush IconBrush;

		void Build(const FOnClicked& OnClicked)
		{
			Icon = SNew(SImage).ColorAndOpacity(FSlateColor::UseForeground());
			Button = SNew(SDsButton)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.OnClicked(OnClicked)
				[
					Icon.ToSharedRef()
				];
			Box = SNew(SBox)[Button.ToSharedRef()];
		}

		void Restyle(const UDsTheme& Theme, FName IconName, EDsControlSize Size,
			FName VariantName = TEXT("icon"))
		{
			if (!Button.IsValid())
			{
				return;
			}
			const float Height = Theme.GetControlHeight(Size);
			Style = FDsStyleCache::GetButtonStyle(Theme, VariantName);
			Button->SetButtonStyle(Style.Get());
			Button->SetContentPadding(FMargin(0.0f));
			Button->SetPressScale(0.95f);
			Button->SetPressAnimDuration(Theme.GetMotionFast());
			Button->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);
			Button->SetPlateSlant(Theme.Metrics.PlateSlant);

			IconBrush = UDsIconLibrary::MakeIconBrush(IconName,
				Theme.ScaleMetric(Theme.Metrics.ButtonIconSize));
			Icon->SetImage(&IconBrush);

			Box->SetWidthOverride(Height);
			Box->SetHeightOverride(Height);
		}

		void Reset()
		{
			Button.Reset();
			Icon.Reset();
			Box.Reset();
			Style.Reset();
		}
	};

	/** A text button whose label is the whole content - pages, breadcrumbs, tabs. */
	struct FTextButton
	{
		TSharedPtr<SDsButton> Button;
		TSharedPtr<STextBlock> Label;
		TSharedPtr<SBox> Box;
		TSharedPtr<const FButtonStyle> Style;

		void Build(const FOnClicked& OnClicked)
		{
			Label = SNew(STextBlock).ColorAndOpacity(FSlateColor::UseForeground());
			Button = SNew(SDsButton)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.OnClicked(OnClicked)
				[
					Label.ToSharedRef()
				];
			Box = SNew(SBox)[Button.ToSharedRef()];
		}

		void Restyle(const UDsTheme& Theme, const FText& Text, EDsControlSize Size, FName VariantName)
		{
			if (!Button.IsValid())
			{
				return;
			}
			const float Height = Theme.GetControlHeight(Size);
			Style = FDsStyleCache::GetButtonStyle(Theme, VariantName);
			Button->SetButtonStyle(Style.Get());
			Button->SetContentPadding(FDsStyles::GetButtonContentPadding(Theme, Size, false));
			Button->SetPressAnimDuration(Theme.GetMotionFast());
			Button->SetFocusRingParams(FDsStyles::MakeFocusRingParams(Theme), Theme.RadiusMD);
			Button->SetPlateSlant(Theme.Metrics.PlateSlant);

			Label->SetText(Text);
			Label->SetFont(FDsStyles::GetButtonFont(Theme, Size));
			Label->SetTransformPolicy(FDsStyles::GetTextCase(Theme.Label));
			Box->SetHeightOverride(Height);
		}

		void Reset()
		{
			Button.Reset();
			Label.Reset();
			Box.Reset();
			Style.Reset();
		}
	};
}
