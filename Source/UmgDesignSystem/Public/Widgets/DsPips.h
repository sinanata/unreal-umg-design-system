// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "DsPips.generated.h"

class SDsPips;

/**
 * A row of the same glyph, lit one by one: stars, lives, charges, rounds left.
 *
 * "Three of five" is read at a glance as a shape - three lit, two not - where
 * "3/5" has to be read as text. Value may be fractional: the pip it lands in
 * is part filled, so the row can run down like a timer and say "one of these
 * is about to go" by itself.
 *
 * A pip swells as it lights. Motion is carried by the lit pips only - set it
 * to Blink while whatever the row counts is unresolved.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsPips : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = TEXT("star");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconSize Size = EDsIconSize::MD;

	/** Overrides the Size preset when greater than zero. Still density-scaled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float CustomSize = 0.0f;

	/** The colour of a lit pip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsAccent Accent = EDsAccent::Warning;

	/** How many pips the row has. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "1", ClampMax = "32"))
	int32 Count = 5;

	/** How many are lit, 0 to Count. A fraction part fills the pip it lands in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "0"))
	float Value = 0.0f;

	/** Which way a part-lit pip fills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsFillDirection Direction = EDsFillDirection::LeftToRight;

	/** Where the artwork begins along the fill axis, as a fraction of the glyph's box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float GlyphStart = 0.08f;

	/** Where the artwork ends along the fill axis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (ClampMin = "0", ClampMax = "1"))
	float GlyphEnd = 0.92f;

	/** A motion the lit pips carry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsIconMotion Motion = EDsIconMotion::None;

	/** Set a soft copy of each glyph just under it, for a row drawn over a game's picture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bShadow = false;

	/**
	 * What a screen reader announces. When empty the row announces its own
	 * count ("3 of 5"), which is right for most rows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	/** Lights the row to a value, easing to it. Pass bAnimate false to place it at once. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetValue(float InValue, bool bAnimate = true);

	UFUNCTION(BlueprintPure, Category = "Design System")
	float GetValue() const { return Value; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetCount(int32 InCount);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMotion(EDsIconMotion InMotion);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetAccent(EDsAccent InAccent);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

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
	void ApplyLabel();
	void HandleThemeChanged();

	TSharedPtr<SDsPips> MyPips;
	FDsThemeBinding ThemeBinding;
};
