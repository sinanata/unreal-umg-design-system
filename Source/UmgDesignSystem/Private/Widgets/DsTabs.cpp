// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsTabs.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsTheme.h"
#include "Widgets/Images/SImage.h"
#include "Slate/SDsButton.h"
#include "Slate/SDsTabStrip.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsTabs::RebuildWidget()
{
	ApplyDsStyle();

	ThemeBinding.Bind(this, &UDsTabs::HandleThemeChanged);

	SAssignNew(ContainerBorder, SBorder)
		[
			SAssignNew(TabsHost, SBox)
		];

	RebuildTabs();
	return ContainerBorder.ToSharedRef();
}

void UDsTabs::ApplyDsStyle()
{
	Params = FDsStyles::MakeTabsParams(ThemeBinding.Resolve(this));
	if (TabsHost.IsValid())
	{
		RefreshTabStates();
	}
}

void UDsTabs::RebuildTabs()
{
	if (!TabsHost.IsValid() || !ContainerBorder.IsValid())
	{
		return;
	}

	const bool bVertical = Orientation == EDsOrientation::Vertical;
	ContainerBorder->SetBorderImage(bVertical ? &Params.NavContainerBrush : &Params.ContainerBrush);
	ContainerBorder->SetPadding(bVertical ? Params.NavContainerPadding : Params.ContainerPadding);

	TabButtons.Reset();
	TabTexts.Reset();

	// Icon brushes are white-fill so UseForeground carries the state ink;
	// size the array up front - Slate keeps pointers into it.
	IconBrushStorage.Reset();
	IconBrushStorage.SetNum(TabLabels.Num());
	for (int32 Index = 0; Index < TabLabels.Num(); ++Index)
	{
		if (TabIcons.IsValidIndex(Index) && !TabIcons[Index].IsNone())
		{
			IconBrushStorage[Index] = UDsIconLibrary::MakeIconBrush(
				TabIcons[Index], Params.NavIconSize, FLinearColor::White);
		}
	}

	auto MakeTabButton = [this, bVertical](int32 Index, TSharedPtr<SDsButton>& OutButton, TSharedPtr<STextBlock>& OutText)
	{
		const bool bHasIcon = TabIcons.IsValidIndex(Index) && !TabIcons[Index].IsNone();
		TSharedRef<SHorizontalBox> Content = SNew(SHorizontalBox);
		if (bHasIcon)
		{
			Content->AddSlot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, Params.NavIconGap, 0.0f)
				[
					SNew(SImage)
					.Image(&IconBrushStorage[Index])
					.ColorAndOpacity(FSlateColor::UseForeground())
				];
		}
		Content->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SAssignNew(OutText, STextBlock)
				.Text(TabLabels[Index])
				.ColorAndOpacity(FSlateColor::UseForeground())
			];

		return SAssignNew(OutButton, SDsButton)
			.ContentPadding(bVertical ? Params.NavItemPadding : Params.TabPadding)
			.HAlign(bVertical ? HAlign_Left : HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([this, Index]()
				{
					SetActiveIndex(Index);
					return FReply::Handled();
				})
			[
				Content
			];
	};

	if (bVertical)
	{
		TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
		for (int32 Index = 0; Index < TabLabels.Num(); ++Index)
		{
			TSharedPtr<SDsButton> Button;
			TSharedPtr<STextBlock> Text;
			const bool bLast = Index == TabLabels.Num() - 1;
			Column->AddSlot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, bLast ? 0.0f : Params.NavItemGap)
				[
					SNew(SBox)
					.HeightOverride(Params.NavItemHeight)
					[
						MakeTabButton(Index, Button, Text)
					]
				];
			TabButtons.Add(Button);
			TabTexts.Add(Text);
		}
		TabsHost->SetContent(Column);
	}
	else
	{
		// Tabs share the strip's width equally and never shrink below text.
		TSharedRef<SDsTabStrip> Strip = SNew(SDsTabStrip);
		for (int32 Index = 0; Index < TabLabels.Num(); ++Index)
		{
			TSharedPtr<SDsButton> Button;
			TSharedPtr<STextBlock> Text;
			Strip->AddSlot()
				.FillWidth(1.0f)
				[
					SNew(SBox)
					.HeightOverride(Params.TabHeight)
					[
						MakeTabButton(Index, Button, Text)
					]
				];
			TabButtons.Add(Button);
			TabTexts.Add(Text);
		}
		TabsHost->SetContent(Strip);
	}

	RefreshTabStates();
}

void UDsTabs::RefreshTabStates()
{
	const bool bVertical = Orientation == EDsOrientation::Vertical;
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		const bool bActive = Index == ActiveIndex;
		if (TabButtons[Index].IsValid())
		{
			TabButtons[Index]->SetButtonStyle(bVertical
				? (bActive ? &Params.ActiveNavItem : &Params.InactiveNavItem)
				: (bActive ? &Params.ActiveTab : &Params.InactiveTab));
			TabButtons[Index]->SetFocusRingParams(Params.Focus, Params.TabRadius);
			TabButtons[Index]->SetPlateSlant(Params.PlateSlant);
			// Tabs do not take the press-scale bounce: a strip of them jumping
			// around reads as noise rather than feedback.
			TabButtons[Index]->SetPressScale(1.0f);
			DsAccessibility::SetLabel(TabButtons[Index], TabLabels.IsValidIndex(Index)
				? TabLabels[Index] : FText::GetEmpty());
			DsAccessibility::SetChildrenAccessible(TabButtons[Index], false);
		}
		if (TabTexts[Index].IsValid())
		{
			// The side nav bolds its active label; the strip is bold throughout.
			TabTexts[Index]->SetFont(bVertical
				? (bActive ? Params.NavFontActive : Params.NavFont)
				: Params.Font);
			TabTexts[Index]->SetTransformPolicy(bVertical ? Params.NavCase : Params.LabelCase);
		}
	}
}

void UDsTabs::SetActiveIndex(int32 InIndex)
{
	const int32 Clamped = FMath::Clamp(InIndex, 0, FMath::Max(0, TabLabels.Num() - 1));
	if (Clamped == ActiveIndex)
	{
		return;
	}
	ActiveIndex = Clamped;
	RefreshTabStates();
	OnTabChanged.Broadcast(ActiveIndex);
	OnTabChangedNative.Broadcast(ActiveIndex);
}

void UDsTabs::SetTabLabels(const TArray<FText>& InLabels)
{
	TabLabels = InLabels;
	ActiveIndex = FMath::Clamp(ActiveIndex, 0, FMath::Max(0, TabLabels.Num() - 1));
	RebuildTabs();
}

void UDsTabs::HandleThemeChanged()
{
	if (TabsHost.IsValid())
	{
		// Style structs are re-filled in place; Slate keeps the same pointers.
		ApplyDsStyle();
	}
}

void UDsTabs::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (TabsHost.IsValid())
	{
		RebuildTabs();
	}
}

void UDsTabs::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ContainerBorder.Reset();
	TabsHost.Reset();
	TabButtons.Reset();
	TabTexts.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsTabs::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
