// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsTextBox.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsTextBox::RebuildWidget()
{
	// The 40px input height comes from a wrapper so it holds regardless of
	// font metrics; the editable box itself stretches to fill it.
	TSharedRef<SWidget> TextBox = Super::RebuildWidget();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsTextBox::HandleThemeChanged);
	}

	return SNew(SBox)
		.HeightOverride(FDsStyles::GetTextBoxHeight())
		.VAlign(VAlign_Fill)
		[
			TextBox
		];
}

void UDsTextBox::ApplyDsStyle()
{
	StyleStorage = FDsStyles::MakeTextBoxStyle(*UDsTheme::Resolve(this));
	SetWidgetStyle(StyleStorage);
}

void UDsTextBox::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsTextBox::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsTextBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsTextBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
