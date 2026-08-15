// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsTextArea.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsTextArea::RebuildWidget()
{
	// Unlike the single-line box, MultiLineEditableTextBox hands Slate its
	// own WidgetStyle member, so writing that member is stable storage.
	ApplyDsStyle();
	TSharedRef<SWidget> TextArea = Super::RebuildWidget();

	ThemeBinding.Bind(this, &UDsTextArea::HandleThemeChanged);

	// Ring width 0: the well's own focused style is the affordance; the scope is
	// here to take Slate's built-in focus rectangle off the inner text widget.
	MyHeightBox = SNew(SBox)
		.VAlign(VAlign_Fill)
		[
			SNew(SDsFocusRing)
			.RingWidth(0.0f)
			[
				TextArea
			]
		];

	ApplyDsStyle();
	return MyHeightBox.ToSharedRef();
}

void UDsTextArea::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	WidgetStyle = *FDsStyleCache::GetTextBoxStyle(Theme, /*bMultiline*/ true);

	if (MyHeightBox.IsValid())
	{
		MyHeightBox->SetMinDesiredHeight(FDsStyles::GetTextAreaMinHeight(Theme));
	}

	DsAccessibility::SetLabel(GetCachedWidget(), GetHintText());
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
	MyHeightBox.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsTextArea::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
