// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsTextBox.h"

#include "DsAccessibility.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsFocusRing.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsTextBox::RebuildWidget()
{
	// The input height comes from a wrapper so it holds regardless of font
	// metrics; the editable box itself stretches to fill it.
	TSharedRef<SWidget> TextBox = Super::RebuildWidget();

	ThemeBinding.Bind(this, &UDsTextBox::HandleThemeChanged);

	// The input's own focus affordance is its style - the well lifts to surface
	// and picks up the focus-ring colour - so the scope draws no ring of its
	// own and is here only to take Slate's built-in rectangle off the inner
	// editable text.
	MyHeightBox = SNew(SBox)
		.VAlign(VAlign_Fill)
		[
			SNew(SDsFocusRing)
			.RingWidth(0.0f)
			[
				TextBox
			]
		];

	ApplyDsStyle();
	return MyHeightBox.ToSharedRef();
}

void UDsTextBox::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	StyleRef = FDsStyleCache::GetTextBoxStyle(Theme, /*bMultiline*/ false);
	SetWidgetStyle(*StyleRef);

	if (MyHeightBox.IsValid())
	{
		MyHeightBox->SetHeightOverride(FDsStyles::GetTextBoxHeight(Theme));
	}

	DsAccessibility::SetLabel(GetCachedWidget(), GetHintText());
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
	MyHeightBox.Reset();
	// After the Slate widgets, which hold the raw pointer into it.
	StyleRef.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsTextBox::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
