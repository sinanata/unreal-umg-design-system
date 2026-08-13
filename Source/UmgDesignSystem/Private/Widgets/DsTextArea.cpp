// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsTextArea.h"

#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsTextArea::RebuildWidget()
{
	// Unlike the single-line box, MultiLineEditableTextBox hands Slate its
	// own WidgetStyle member, so writing that member is stable storage.
	ApplyDsStyle();
	TSharedRef<SWidget> TextArea = Super::RebuildWidget();

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsTextArea::HandleThemeChanged);
	}

	return SNew(SBox)
		.MinDesiredHeight(FDsStyles::GetTextAreaMinHeight())
		.VAlign(VAlign_Fill)
		[
			TextArea
		];
}

void UDsTextArea::ApplyDsStyle()
{
	WidgetStyle = FDsStyles::MakeTextAreaStyle(*UDsTheme::Resolve(this));
}

void UDsTextArea::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		// SynchronizeProperties pushes &WidgetStyle back into the live widget.
		SynchronizeProperties();
	}
}

void UDsTextArea::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsTextArea::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsTextArea::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
