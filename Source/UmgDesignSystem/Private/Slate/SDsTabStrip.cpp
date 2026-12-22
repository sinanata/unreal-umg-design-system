// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Slate/SDsTabStrip.h"

#include "Layout/ArrangedChildren.h"
#include "Layout/FlowDirection.h"
#include "Layout/Geometry.h"

TArray<float> SDsTabStrip::ShareWidths(TConstArrayView<float> Wanted, float Whole)
{
	TArray<float> Widths(Wanted.GetData(), Wanted.Num());
	if (Widths.IsEmpty())
	{
		return Widths;
	}

	float Sum = 0.0f;
	for (const float Want : Wanted)
	{
		Sum += Want;
	}

	if (Sum >= Whole)
	{
		const float Part = Sum > 0.0f ? Whole / Sum : 0.0f;
		for (float& Width : Widths)
		{
			Width *= Part;
		}
		return Widths;
	}

	// Whoever does not fit an even share keeps what it asks for, which makes
	// the share of the rest smaller: again, until everyone left fits it. There
	// is always somebody left, since all of them together fit the strip.
	TBitArray<> Kept(false, Widths.Num());
	float Left = Whole;
	int32 Sharing = Widths.Num();
	for (bool bAgain = true; bAgain;)
	{
		bAgain = false;
		const float Share = Left / Sharing;
		for (int32 Index = 0; Index < Widths.Num(); ++Index)
		{
			if (!Kept[Index] && Sharing > 1 && Wanted[Index] > Share)
			{
				Kept[Index] = true;
				Left -= Wanted[Index];
				--Sharing;
				bAgain = true;
			}
		}
	}

	for (int32 Index = 0; Index < Widths.Num(); ++Index)
	{
		if (!Kept[Index])
		{
			Widths[Index] = Left / Sharing;
		}
	}
	return Widths;
}

void SDsTabStrip::OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const
{
	TArray<float> Wanted;
	Wanted.Reserve(Children.Num());
	for (int32 Index = 0; Index < Children.Num(); ++Index)
	{
		Wanted.Add(static_cast<float>(Children[Index].GetWidget()->GetDesiredSize().X));
	}

	const FVector2f Whole = AllottedGeometry.GetLocalSize();
	const TArray<float> Widths = ShareWidths(Wanted, Whole.X);

	float At = 0.0f;
	for (int32 Index = 0; Index < Children.Num(); ++Index)
	{
		const bool bFromRight = GSlateFlowDirection == EFlowDirection::RightToLeft;
		const float Left = bFromRight ? Whole.X - At - Widths[Index] : At;
		ArrangedChildren.AddWidget(AllottedGeometry.MakeChild(
			Children[Index].GetWidget(), FVector2f(Left, 0.0f), FVector2f(Widths[Index], Whole.Y)));
		At += Widths[Index];
	}
}
