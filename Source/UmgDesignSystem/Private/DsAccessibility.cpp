// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsAccessibility.h"

#include "DsSettings.h"
#include "Widgets/SWidget.h"

namespace DsAccessibility
{
	bool IsEnabled()
	{
#if WITH_ACCESSIBILITY
		const UDsSettings* Settings = GetDefault<UDsSettings>();
		return Settings == nullptr || Settings->bScreenReaderSupport;
#else
		return false;
#endif
	}

#if WITH_ACCESSIBILITY
	static void Apply(const TSharedPtr<SWidget>& Widget, EAccessibleBehavior Behavior,
		const TAttribute<FText>& Text)
	{
		if (Widget.IsValid() && IsEnabled())
		{
			Widget->SetAccessibleBehavior(Behavior, Text, EAccessibleType::Main);
			Widget->SetAccessibleBehavior(Behavior, Text, EAccessibleType::Summary);
		}
	}
#endif

	void SetLabel(const TSharedPtr<SWidget>& Widget, const FText& Label)
	{
#if WITH_ACCESSIBILITY
		// An empty label would announce as nothing at all; fall back to letting
		// Slate find something rather than silencing the control.
		if (Label.IsEmpty())
		{
			Apply(Widget, EAccessibleBehavior::Auto, TAttribute<FText>());
			return;
		}
		Apply(Widget, EAccessibleBehavior::Custom, TAttribute<FText>(Label));
#endif
	}

	void SetAuto(const TSharedPtr<SWidget>& Widget)
	{
#if WITH_ACCESSIBILITY
		Apply(Widget, EAccessibleBehavior::Auto, TAttribute<FText>());
#endif
	}

	void SetDecorative(const TSharedPtr<SWidget>& Widget)
	{
#if WITH_ACCESSIBILITY
		Apply(Widget, EAccessibleBehavior::NotAccessible, TAttribute<FText>());
#endif
	}

	void SetChildrenAccessible(const TSharedPtr<SWidget>& Widget, bool bAccessible)
	{
#if WITH_ACCESSIBILITY
		if (Widget.IsValid() && IsEnabled())
		{
			Widget->SetCanChildrenBeAccessible(bAccessible);
		}
#endif
	}
}
