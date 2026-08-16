// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsThemeBinding.h"
#include "Components/Widget.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SBoxPanel.h"
#include "DsSearchBox.generated.h"

class SBorder;
class SBox;
class SEditableTextBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsSearchTextEvent, const FText&, Text);

/**
 * A search field (ds-search): the 40px input well with an always-visible
 * 18px magnifier on the left and a clear button that appears on the right
 * while a term is entered. The well border brightens on hover and lifts to
 * surface with an accent border on focus, like every Ds input.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSearchBox : public UWidget
{
	GENERATED_BODY()

public:
	/** Greyed prompt shown while empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FText HintText;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsSearchTextEvent OnTextChanged;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsSearchTextEvent OnTextCommitted;

	/** C++ mirrors of the two events above. */
	TMulticastDelegate<void(const FText&)> OnTextChangedNative;
	TMulticastDelegate<void(const FText&)> OnTextCommittedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	FText GetText() const;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetText(const FText& InText);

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

	// Slate reads all of these by pointer; the members outlive the widget.
	FSlateBrush WellBrush;
	FSlateBrush WellHoverBrush;
	FSlateBrush WellFocusBrush;
	FSlateBrush GlassBrush;
	FSlateBrush ClearBrush;
	FEditableTextBoxStyle FieldStyle;
	FButtonStyle ClearButtonStyle;

	/** Inner padding, resolved from the spacing scale on every restyle. */
	FMargin FieldPadding;

	TSharedPtr<SBorder> MyWell;
	TSharedPtr<SBox> MyHeightBox;
	TSharedPtr<SEditableTextBox> MyField;

	/** Slot padding follows the spacing scale, so it is pushed on restyle. */
	SHorizontalBox::FSlot* GlassSlot = nullptr;
	SHorizontalBox::FSlot* ClearSlot = nullptr;
	FText CurrentText;
	FDsThemeBinding ThemeBinding;
};
