// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsPagination.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

struct FDsPaginationButtons
{
	DsWidgetHelpers::FIconButton Previous;
	DsWidgetHelpers::FIconButton Next;
	TArray<TSharedPtr<DsWidgetHelpers::FTextButton>> Pages;
};

TSharedRef<SWidget> UDsPagination::RebuildWidget()
{
	Buttons = MakePimpl<FDsPaginationButtons>();

	MyRow = SNew(SHorizontalBox);

	ThemeBinding.Bind(this, &UDsPagination::HandleThemeChanged);

	RebuildPages();
	return MyRow.ToSharedRef();
}

void UDsPagination::ComputeVisiblePages(TArray<int32>& OutPages) const
{
	OutPages.Reset();

	const int32 Total = FMath::Max(PageCount, 1);
	const int32 Window = FMath::Clamp(MaxVisiblePages, 3, Total);

	if (Total <= Window)
	{
		for (int32 Page = 0; Page < Total; ++Page)
		{
			OutPages.Add(Page);
		}
		return;
	}

	// First and last are always reachable; the middle slides with the current
	// page. Two slots go to the anchors, so the sliding run gets Window - 2.
	const int32 Run = Window - 2;
	int32 Start = FMath::Clamp(CurrentPage - Run / 2, 1, Total - 1 - Run);

	OutPages.Add(0);
	if (Start > 1)
	{
		OutPages.Add(INDEX_NONE);
	}
	for (int32 Offset = 0; Offset < Run; ++Offset)
	{
		OutPages.Add(Start + Offset);
	}
	if (Start + Run < Total - 1)
	{
		OutPages.Add(INDEX_NONE);
	}
	OutPages.Add(Total - 1);
}

void UDsPagination::RebuildPages()
{
	if (!MyRow.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Gap = Theme.GetSpace(EDsSpace::S1);

	MyRow->ClearChildren();
	Buttons->Pages.Reset();

	Buttons->Previous.Build(FOnClicked::CreateUObject(this, &UDsPagination::HandleGoTo,
		CurrentPage - 1));
	MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, Gap, 0.0f)
		[
			Buttons->Previous.Box.ToSharedRef()
		];

	TArray<int32> Pages;
	ComputeVisiblePages(Pages);

	for (const int32 Page : Pages)
	{
		if (Page == INDEX_NONE)
		{
			// The ellipsis is a label, not a button: there is no single page it
			// could sensibly navigate to.
			MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.0f)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("PaginationEllipsis", "…"))
					.Font(Theme.MakeFontInfo(EDsTextRole::Body1))
					.ColorAndOpacity(FSlateColor(Theme.TextDisabled))
				];
			continue;
		}

		TSharedRef<DsWidgetHelpers::FTextButton> PageButton =
			MakeShared<DsWidgetHelpers::FTextButton>();
		PageButton->Build(FOnClicked::CreateUObject(this, &UDsPagination::HandleGoTo, Page));
		Buttons->Pages.Add(PageButton);

		MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.0f)
			[
				PageButton->Box.ToSharedRef()
			];
	}

	Buttons->Next.Build(FOnClicked::CreateUObject(this, &UDsPagination::HandleGoTo,
		CurrentPage + 1));
	MyRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Gap, 0.0f, 0.0f, 0.0f)
		[
			Buttons->Next.Box.ToSharedRef()
		];

	ApplyDsStyle();
}

void UDsPagination::ApplyDsStyle()
{
	if (!MyRow.IsValid() || !Buttons)
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const int32 Total = FMath::Max(PageCount, 1);

	Buttons->Previous.Restyle(Theme, TEXT("chevron_left"), Size, TEXT("ghost"));
	Buttons->Next.Restyle(Theme, TEXT("chevron_right"), Size, TEXT("ghost"));
	Buttons->Previous.Button->SetEnabled(CurrentPage > 0);
	Buttons->Next.Button->SetEnabled(CurrentPage < Total - 1);

	DsAccessibility::SetLabel(Buttons->Previous.Button, LOCTEXT("PrevPage", "Previous page"));
	DsAccessibility::SetLabel(Buttons->Next.Button, LOCTEXT("NextPage", "Next page"));

	TArray<int32> Pages;
	ComputeVisiblePages(Pages);
	Pages.RemoveAll([](int32 Page) { return Page == INDEX_NONE; });

	for (int32 Index = 0; Index < Buttons->Pages.Num() && Index < Pages.Num(); ++Index)
	{
		const int32 Page = Pages[Index];
		const bool bActive = Page == CurrentPage;
		// The current page wears the primary fill; the rest are ghosts. One
		// filled button in the row is what makes "where am I" instant.
		Buttons->Pages[Index]->Restyle(Theme,
			FText::AsNumber(Page + 1), Size,
			bActive ? TEXT("primary") : TEXT("ghost"));
		Buttons->Pages[Index]->Box->SetMinDesiredWidth(Theme.GetControlHeight(Size));
		DsAccessibility::SetLabel(Buttons->Pages[Index]->Button,
			FText::Format(LOCTEXT("GoToPage", "Page {0}"), FText::AsNumber(Page + 1)));
	}
}

void UDsPagination::HandleThemeChanged()
{
	if (MyRow.IsValid())
	{
		RebuildPages();
	}
}

FReply UDsPagination::HandleGoTo(int32 Page)
{
	SetCurrentPage(Page);
	return FReply::Handled();
}

void UDsPagination::SetCurrentPage(int32 InPage)
{
	const int32 Clamped = FMath::Clamp(InPage, 0, FMath::Max(PageCount - 1, 0));
	if (Clamped != CurrentPage)
	{
		CurrentPage = Clamped;
		// The window slides, so the row is rebuilt rather than restyled.
		RebuildPages();
		OnPageChanged.Broadcast(CurrentPage);
		OnPageChangedNative.Broadcast(CurrentPage);
	}
}

void UDsPagination::SetPageCount(int32 InPageCount)
{
	PageCount = FMath::Max(InPageCount, 1);
	CurrentPage = FMath::Clamp(CurrentPage, 0, PageCount - 1);
	RebuildPages();
}

void UDsPagination::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	PageCount = FMath::Max(PageCount, 1);
	CurrentPage = FMath::Clamp(CurrentPage, 0, PageCount - 1);
	if (MyRow.IsValid())
	{
		RebuildPages();
	}
}

void UDsPagination::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyRow.Reset();
	if (Buttons)
	{
		Buttons->Previous.Reset();
		Buttons->Next.Reset();
		Buttons->Pages.Reset();
	}
	Buttons.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsPagination::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
