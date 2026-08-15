// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsScrollBox.h"

#include "Framework/Application/SlateApplication.h"

void SDsScrollBox::CollectFocusableContent(const TSharedRef<SWidget>& From,
	TArray<TSharedRef<SWidget>>& Out) const
{
	if (FChildren* Children = From->GetChildren())
	{
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
			if (!Child->GetVisibility().IsVisible() || !Child->IsEnabled())
			{
				continue;
			}

			// A focusable widget is the stop, not a container to search inside:
			// that is how navigation treats it, and descending would offer its
			// parts as separate destinations.
			if (Child->SupportsKeyboardFocus())
			{
				Out.Add(Child);
			}
			else
			{
				CollectFocusableContent(Child, Out);
			}
		}
	}
}

bool SDsScrollBox::SupportsKeyboardFocus() const
{
	switch (FocusMode)
	{
	case EDsScrollFocus::Always: return true;
	case EDsScrollFocus::Never: return false;
	default: break;
	}

	// Auto: the region is a destination only when nothing inside it is. A page
	// of controls is reached through those controls, and taking focus itself
	// would only add a stop that shows nothing; a wall of text has no other way
	// to be scrolled without a mouse.
	if (FocusableContentFrame != GFrameCounter)
	{
		FocusableContentFrame = GFrameCounter;
		TArray<TSharedRef<SWidget>> Focusable;
		CollectFocusableContent(const_cast<SDsScrollBox*>(this)->AsShared(), Focusable);
		bContentHasFocusableWidget = Focusable.Num() > 0;
	}
	return !bContentHasFocusableWidget;
}

TSharedPtr<SWidget> SDsScrollBox::FindAdjacentControl(const TSharedPtr<SWidget>& Current,
	bool bDownwards) const
{
	TArray<TSharedRef<SWidget>> Candidates;
	CollectFocusableContent(const_cast<SDsScrollBox*>(this)->AsShared(), Candidates);
	if (Candidates.Num() == 0)
	{
		return nullptr;
	}

	// Focus sitting on the region itself (or on something outside it) means we
	// are stepping in: take the first control from the top, or the last from
	// the bottom, so entering from either end reads the way it looks.
	const int32 CurrentIndex = Current.IsValid()
		? Candidates.IndexOfByPredicate([&Current](const TSharedRef<SWidget>& W) { return W == Current; })
		: INDEX_NONE;
	if (CurrentIndex == INDEX_NONE)
	{
		return bDownwards ? Candidates[0] : Candidates.Last();
	}

	// Geometry first, so a row of buttons drops to the row beneath it rather
	// than to whatever is next in tree order.
	//
	// Only while we know where we are, though. Slate caches a widget's geometry
	// from its paint pass, so a control that has just been navigated to from
	// off screen has none yet - and comparing everything against an empty rect
	// at the origin makes the whole page look like it is below us, which walks
	// straight back to the top of the page and loops there.
	const FSlateRect From = Candidates[CurrentIndex]->GetTickSpaceGeometry().GetLayoutBoundingRect();
	const bool bKnowWhereWeAre = !From.GetSize().IsNearlyZero();

	TSharedPtr<SWidget> Best;
	float BestScore = TNumericLimits<float>::Max();
	for (int32 Index = 0; bKnowWhereWeAre && Index < Candidates.Num(); ++Index)
	{
		if (Index == CurrentIndex)
		{
			continue;
		}

		const FSlateRect To = Candidates[Index]->GetTickSpaceGeometry().GetLayoutBoundingRect();
		if (To.GetSize().IsNearlyZero())
		{
			// Never painted, so it has no geometry to compare. Slate caches a
			// widget's geometry from its paint pass, and a scroll box culls
			// everything past its edges - which is exactly the content this
			// search exists to reach. Tree order picks these up below.
			continue;
		}

		const float Travel = bDownwards ? (To.Top - From.Top) : (From.Top - To.Top);
		if (Travel <= 1.0f)
		{
			// Level with us or behind us: a row-mate, and row-mates belong to
			// left and right.
			continue;
		}

		// Anything the current control overlaps horizontally is directly under
		// the thumb, so it wins over something nearer but off to one side.
		const float Overlap = FMath::Min(To.Right, From.Right) - FMath::Max(To.Left, From.Left);
		const float Sideways = Overlap > 0.0f
			? 0.0f
			: FMath::Abs(To.GetCenter().X - From.GetCenter().X);

		const float Score = Travel + Sideways * 3.0f;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidates[Index];
		}
	}

	if (Best.IsValid())
	{
		return Best;
	}

	// Nothing on screen in that direction. Rather than end the chain at the
	// fold, step to the neighbour in tree order - which in a page that flows
	// top to bottom is the next control a reader would meet - and let the
	// scroll bring it into view. From there it has geometry again and the
	// spatial rule takes back over.
	const int32 NextIndex = CurrentIndex + (bDownwards ? 1 : -1);
	return Candidates.IsValidIndex(NextIndex)
		? TSharedPtr<SWidget>(Candidates[NextIndex])
		: TSharedPtr<SWidget>();
}

FNavigationReply SDsScrollBox::OnNavigation(const FGeometry& MyGeometry,
	const FNavigationEvent& InNavigationEvent)
{
	const EUINavigation Direction = InNavigationEvent.GetNavigationType();
	const bool bDownwards = Direction == EUINavigation::Down;
	const bool bUpwards = Direction == EUINavigation::Up;

	if (GetOrientation() == Orient_Vertical && (bDownwards || bUpwards)
		&& FSlateApplication::IsInitialized())
	{
		const TSharedPtr<SWidget> Focused =
			FSlateApplication::Get().GetUserFocusedWidget(InNavigationEvent.GetUserIndex());

		if (const TSharedPtr<SWidget> Next = FindAdjacentControl(Focused, bDownwards))
		{
			ScrollDescendantIntoView(Next, bAnimateNavigationScroll,
				EDescendantScrollDestination::IntoView, NavigationPadding);
			return FNavigationReply::Explicit(Next);
		}
	}

	// Nothing left in that direction: hand it back, so the page can be left the
	// way any other control is left.
	return SScrollBox::OnNavigation(MyGeometry, InNavigationEvent);
}
