// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Templates/PimplPtr.h"
#include "DsPagination.generated.h"

class SHorizontalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsPageEvent, int32, PageIndex);

/**
 * Page navigation: previous, a windowed run of page numbers, next.
 *
 * Long ranges collapse with an ellipsis so the control keeps a stable width -
 * a leaderboard with 400 pages must not push the rest of the row off screen.
 * Pages are zero-based in the API and one-based on screen, which is the split
 * that stops off-by-one bugs at the boundary rather than inside a loop.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsPagination : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "1"))
	int32 PageCount = 1;

	/** Zero-based. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	int32 CurrentPage = 0;

	/** How many numbered buttons to show before collapsing with an ellipsis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "3"))
	int32 MaxVisiblePages = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Small;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsPageEvent OnPageChanged;

	/** C++ mirror of OnPageChanged. */
	TMulticastDelegate<void(int32)> OnPageChangedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetCurrentPage(int32 InPage);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetPageCount(int32 InPageCount);

	UFUNCTION(BlueprintPure, Category = "Design System")
	int32 GetCurrentPage() const { return CurrentPage; }

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	/** Rebuilds the button row; the visible window changes with the page. */
	void RebuildPages();
	FReply HandleGoTo(int32 Page);

	/** The page indices to show, with INDEX_NONE marking an ellipsis. */
	void ComputeVisiblePages(TArray<int32>& OutPages) const;

	TSharedPtr<SHorizontalBox> MyRow;
	TPimplPtr<struct FDsPaginationButtons> Buttons;

	FDsThemeBinding ThemeBinding;
};
