// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsPips.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsPips.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsPips::RebuildWidget()
{
	MyPips = SNew(SDsPips)
		.Count(Count)
		.Value(Value);
	ThemeBinding.Bind(this, &UDsPips::HandleThemeChanged);
	ApplyDsStyle();
	return MyPips.ToSharedRef();
}

void UDsPips::ApplyDsStyle()
{
	if (!MyPips.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Pixels = CustomSize > 0.0f ? Theme.ScaleMetric(CustomSize) : Theme.GetIconSize(Size);

	FDsPipsStyleParams Params = FDsStyles::MakePipsParams(Theme, Accent, bShadow);
	Params.Glyph = UDsIconLibrary::MakeIconBrush(Icon, Pixels);
	Params.Size = Pixels;

	MyPips->SetStyleParams(Params);
	MyPips->SetCount(Count);
	MyPips->SetDirection(Direction);
	MyPips->SetGlyphExtent(GlyphStart, GlyphEnd);
	MyPips->SetMotion(Motion);

	ApplyLabel();
}

void UDsPips::ApplyLabel()
{
	if (!MyPips.IsValid())
	{
		return;
	}

	// A row of unlabelled shapes reads as nothing aloud; its count is the one
	// thing it has to say, so it says that unless told to say something else.
	DsAccessibility::SetLabel(MyPips, AccessibleLabel.IsEmpty()
		? FText::Format(LOCTEXT("PipsCount", "{0} of {1}"),
			FText::AsNumber(FMath::RoundToInt32(Value)), FText::AsNumber(Count))
		: AccessibleLabel);
}

void UDsPips::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsPips::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (MyPips.IsValid())
	{
		MyPips->SetValue(Value, /*bAnimate*/ false);
	}
}

void UDsPips::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyPips.Reset();
	ThemeBinding.Unbind();
}

void UDsPips::SetValue(float InValue, bool bAnimate)
{
	const int32 Before = FMath::RoundToInt32(Value);
	Value = FMath::Clamp(InValue, 0.0f, static_cast<float>(Count));
	if (MyPips.IsValid())
	{
		MyPips->SetValue(Value, bAnimate);
		// Announced on a whole pip, never on a draining fraction: a row used
		// as a timer would otherwise talk every frame.
		if (FMath::RoundToInt32(Value) != Before)
		{
			ApplyLabel();
		}
	}
}

void UDsPips::SetCount(int32 InCount)
{
	Count = FMath::Clamp(InCount, 1, 32);
	Value = FMath::Min(Value, static_cast<float>(Count));
	if (MyPips.IsValid())
	{
		MyPips->SetCount(Count);
		ApplyLabel();
	}
}

void UDsPips::SetMotion(EDsIconMotion InMotion)
{
	Motion = InMotion;
	if (MyPips.IsValid())
	{
		MyPips->SetMotion(Motion);
	}
}

void UDsPips::SetAccent(EDsAccent InAccent)
{
	if (Accent != InAccent)
	{
		Accent = InAccent;
		ApplyDsStyle();
	}
}

void UDsPips::SetIcon(FName InIcon)
{
	if (Icon != InIcon)
	{
		Icon = InIcon;
		ApplyDsStyle();
	}
}

#if WITH_EDITOR
const FText UDsPips::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
