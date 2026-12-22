// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsBreadcrumb.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

struct FDsBreadcrumbParts
{
	TArray<TSharedPtr<DsWidgetHelpers::FTextButton>> Links;
	TArray<TSharedPtr<SImage>> Separators;
	TArray<FSlateBrush> SeparatorBrushes;
	TSharedPtr<STextBlock> Current;
};

TSharedRef<SWidget> UDsBreadcrumb::RebuildWidget()
{
	Parts = MakePimpl<FDsBreadcrumbParts>();
	MyRow = SNew(SHorizontalBox);

	ThemeBinding.Bind(this, &UDsBreadcrumb::HandleThemeChanged);

	RebuildSegments();
	return MyRow.ToSharedRef();
}

void UDsBreadcrumb::RebuildSegments()
{
	if (!MyRow.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	MyRow->ClearChildren();
	Parts->Links.Reset();
	Parts->Separators.Reset();
	Parts->Current.Reset();

	// Brushes are handed to Slate by pointer, so the array is sized up front
	// and never grown again while those pointers are live.
	Parts->SeparatorBrushes.Reset();
	Parts->SeparatorBrushes.SetNum(FMath::Max(Segments.Num() - 1, 0));

	const int32 Last = Segments.Num() - 1;
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		if (Index == Last)
		{
			// The current page: a label, not a link.
			MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
				[
					SAssignNew(Parts->Current, STextBlock)
					.Text(Segments[Index])
				];
			break;
		}

		TSharedRef<DsWidgetHelpers::FTextButton> Link = MakeShared<DsWidgetHelpers::FTextButton>();
		Link->Build(FOnClicked::CreateUObject(this, &UDsBreadcrumb::HandleSegmentClicked, Index));
		Parts->Links.Add(Link);

		MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[
				Link->Box.ToSharedRef()
			];

		TSharedPtr<SImage> Separator;
		MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[
				SAssignNew(Separator, SImage)
				.Image(&Parts->SeparatorBrushes[Index])
			];
		Parts->Separators.Add(Separator);
	}

	ApplyDsStyle();
}

void UDsBreadcrumb::ApplyDsStyle()
{
	if (!MyRow.IsValid() || !Parts)
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float IconSize = Theme.GetIconSize(EDsIconSize::XS);

	for (int32 Index = 0; Index < Parts->Links.Num(); ++Index)
	{
		if (Segments.IsValidIndex(Index))
		{
			Parts->Links[Index]->Restyle(Theme, Segments[Index], Size, TEXT("ghost"));
			// Ancestors read as secondary so the current page is the one that
			// stands out; hover lifts them, which is what says "clickable".
			FDsStyles::SetTextRole(*Parts->Links[Index]->Label, Theme, EDsTextRole::Body2);
			DsAccessibility::SetLabel(Parts->Links[Index]->Button, Segments[Index]);
		}
	}

	for (int32 Index = 0; Index < Parts->Separators.Num(); ++Index)
	{
		if (Parts->SeparatorBrushes.IsValidIndex(Index))
		{
			Parts->SeparatorBrushes[Index] = UDsIconLibrary::MakeIconBrush(
				TEXT("chevron_right"), IconSize, Theme.TextDisabled);
			Parts->Separators[Index]->SetImage(&Parts->SeparatorBrushes[Index]);
			DsAccessibility::SetDecorative(Parts->Separators[Index]);
		}
	}

	if (Parts->Current.IsValid())
	{
		Parts->Current->SetFont(Theme.MakeFontInfo(Theme.Body2.Size, EDsFontWeight::SemiBold, Theme.Body2.LetterSpacing));
		Parts->Current->SetTransformPolicy(FDsStyles::GetTextCase(Theme.Body2));
		Parts->Current->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
		Parts->Current->SetMargin(FMargin(Theme.GetSpace(EDsSpace::S2), 0.0f, 0.0f, 0.0f));
	}
}

void UDsBreadcrumb::HandleThemeChanged()
{
	if (MyRow.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsBreadcrumb::HandleSegmentClicked(int32 Index)
{
	OnSegmentClicked.Broadcast(Index);
	OnSegmentClickedNative.Broadcast(Index);
	return FReply::Handled();
}

void UDsBreadcrumb::SetSegments(const TArray<FText>& InSegments)
{
	Segments = InSegments;
	RebuildSegments();
}

void UDsBreadcrumb::TruncateTo(int32 Index)
{
	if (Segments.IsValidIndex(Index) && Index < Segments.Num() - 1)
	{
		Segments.SetNum(Index + 1);
		RebuildSegments();
	}
}

void UDsBreadcrumb::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyRow.IsValid())
	{
		RebuildSegments();
	}
}

void UDsBreadcrumb::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyRow.Reset();
	Parts.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsBreadcrumb::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
