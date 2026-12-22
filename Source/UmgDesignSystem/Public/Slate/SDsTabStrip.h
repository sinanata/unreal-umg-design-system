// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SBoxPanel.h"

/**
 * The row a horizontal tab strip lays its tabs in.
 *
 * Tabs share the strip's width equally for as long as every label fits its
 * share. A label that does not takes the width it needs first, and the others
 * share what is left; a strip narrower than all its labels together takes the
 * same part off each of them. An even split alone cuts the longest label of
 * every strip that is only as wide as its labels.
 */
class UMGDESIGNSYSTEM_API SDsTabStrip : public SHorizontalBox
{
public:
	/** How wide each tab stands in a strip `Whole` wide, given the width each one asks for. */
	static TArray<float> ShareWidths(TConstArrayView<float> Wanted, float Whole);

	// SWidget interface
	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override;
	// End SWidget interface
};
