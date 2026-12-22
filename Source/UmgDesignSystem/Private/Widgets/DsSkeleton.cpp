// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSkeleton.h"

#include "DsAccessibility.h"
#include "DsTheme.h"
#include "Slate/SDsSkeleton.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsSkeleton::RebuildWidget()
{
	MySkeleton = SNew(SDsSkeleton);
	ThemeBinding.Bind(this, &UDsSkeleton::HandleThemeChanged);
	ApplyDsStyle();
	return MySkeleton.ToSharedRef();
}

void UDsSkeleton::ApplyDsStyle()
{
	if (!MySkeleton.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	// Defaults per shape: a line stands in for a row of body text, a block for
	// a control, a circle for an avatar at the same control height.
	float ResolvedHeight = Height;
	if (ResolvedHeight <= 0.0f)
	{
		ResolvedHeight = Shape == EDsSkeletonShape::Line
			? Theme.Body1.Size * Theme.TextScale
			: Theme.GetControlHeight(EDsControlSize::Medium);
	}

	float ResolvedWidth = Width;
	if (ResolvedWidth <= 0.0f)
	{
		ResolvedWidth = Shape == EDsSkeletonShape::Circle
			? ResolvedHeight
			: Theme.GetSpace(EDsSpace::S8) * 4.0f;
	}
	if (Shape == EDsSkeletonShape::Circle)
	{
		ResolvedWidth = ResolvedHeight;
	}

	const float Radius = Shape == EDsSkeletonShape::Circle
		? ResolvedHeight * 0.5f
		: Shape == EDsSkeletonShape::Line ? FDsStyles::GetPillRadius(Theme, ResolvedHeight) : Theme.RadiusMD;

	// The pulse rides the theme's own transition duration, so reduced motion
	// stops it without this widget knowing the setting exists.
	MySkeleton->SetSkeletonStyle(
		Theme.SurfaceElevated,
		Theme.SurfaceHover,
		Radius,
		FVector2f(ResolvedWidth, ResolvedHeight),
		Theme.GetMotionMedium() * 6.0f);

	DsAccessibility::SetDecorative(MySkeleton);
}

void UDsSkeleton::HandleThemeChanged()
{
	if (MySkeleton.IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSkeleton::SetShape(EDsSkeletonShape InShape)
{
	Shape = InShape;
	ApplyDsStyle();
}

void UDsSkeleton::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsSkeleton::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MySkeleton.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSkeleton::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
