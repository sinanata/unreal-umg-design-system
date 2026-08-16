// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Templates/PimplPtr.h"
#include "DsBreadcrumb.generated.h"

class SHorizontalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsBreadcrumbEvent, int32, SegmentIndex);

/**
 * A trail of where you are: clickable ancestors, chevron separators, and a
 * final segment that is a label rather than a link.
 *
 * The last segment is deliberately not clickable - it is the page you are on,
 * and offering to navigate there is a small lie that costs trust in every
 * other control on the screen.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsBreadcrumb : public UWidget
{
	GENERATED_BODY()

public:
	/** Root first, current page last. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	TArray<FText> Segments;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Small;

	/** Fired with the index of a clicked ancestor. Never fires for the last one. */
	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsBreadcrumbEvent OnSegmentClicked;

	/** C++ mirror of OnSegmentClicked. */
	TMulticastDelegate<void(int32)> OnSegmentClickedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetSegments(const TArray<FText>& InSegments);

	/** Drop everything after Index, as if the user had clicked it. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void TruncateTo(int32 Index);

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
	void RebuildSegments();
	void ApplyDsStyle();
	void HandleThemeChanged();
	FReply HandleSegmentClicked(int32 Index);

	TSharedPtr<SHorizontalBox> MyRow;
	TPimplPtr<struct FDsBreadcrumbParts> Parts;

	FDsThemeBinding ThemeBinding;
};
