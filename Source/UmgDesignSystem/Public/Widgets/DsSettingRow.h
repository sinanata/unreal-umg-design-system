// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "DsSettingRow.generated.h"

class SBorder;
class SBox;
class STextBlock;

/**
 * One line of a settings screen: a label, an optional line of explanation, and
 * the control that changes it.
 *
 * The control is this widget's child, so any Ds widget - a toggle, a slider, a
 * dropdown, a badge showing a key binding - drops straight in. That is the
 * whole design: a settings page is thirty of these, and the thing that makes
 * one look built rather than assembled is that the label column, the control
 * column, and the separators line up without anyone measuring.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsSettingRow : public UContentWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Label;

	/** One sentence. Says what the setting does, not that it is a setting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (MultiLine = true))
	FText Description;

	/** Hairline under the row, for stacking without a separate divider. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bSeparator = true;

	/** Width reserved for the control column; the label takes the rest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float ControlWidth = 220.0f;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetLabel(FText InLabel);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetDescription(FText InDescription);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	// UPanelWidget interface
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;
	// End UPanelWidget interface

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();

	FSlateBrush RowBrush;

	TSharedPtr<SBorder> MyRow;
	TSharedPtr<STextBlock> MyLabel;
	TSharedPtr<STextBlock> MyDescription;
	TSharedPtr<SBox> MyControlBox;

	FDsThemeBinding ThemeBinding;
};
