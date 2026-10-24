// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "DsGalleryWidget.generated.h"

class UBorder;
class UDsButton;
class UDsDragChip;
class UDsDropZone;
class UDsScrollBox;
class UDsText;
class UDsTheme;
class UDsToggle;
class UHorizontalBox;
class UImage;
class UPanelWidget;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;
class UWrapBox;

/**
 * The living style guide: every design-system widget in every variant, a
 * shelf of preset palettes, composed patterns (cards, dialogs, toasts, empty
 * states, steppers, avatars), and a live dark/light switch - built entirely
 * in C++, no Blueprint asset, no content. Drop it in any screen, create it
 * from code, or type `Ds.Gallery` at the console during PIE.
 *
 * Sections are fixed-width cards in a wrapping grid, so the page reflows
 * with the viewport: foundations first (colors with the palette shelf,
 * typography), then controls, then composed patterns.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsGalleryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fired by the gallery's close button; the host decides how to close. */
	FSimpleDelegate OnCloseRequested;

	/** Scrolls the section list to the bottom (used by `Ds.Gallery end`). */
	void ScrollGalleryToEnd();

	/**
	 * Scrolls a section to the top, found by any part of its title with the
	 * spaces left out (`Ds.Gallery at:glass`). False when no title matches.
	 */
	bool ScrollGalleryToSection(const FString& SectionName);

	/** Activates a palette-shelf entry by name, e.g. "Tokyo" (`Ds.Gallery tokyo`). */
	bool ApplyPaletteByName(const FString& PaletteName);

	virtual bool Initialize() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

private:
	void BuildContent();

	/** Explicit rules across the header-to-page boundary. Needs a live Slate tree. */
	void WireHeaderNavigation();

	// Small construction helpers.

	/**
	 * Starts a new section card in the grid: fixed width, surface fill,
	 * hairline border, an uppercase tracked title - and makes it the target
	 * of AddRow/AddWrapRow until the next BeginSection.
	 */
	UVerticalBox* BeginSection(const FString& Label, float Width);
	UHorizontalBox* AddRow(float TopPadding = 8.0f);
	UWrapBox* AddWrapRow(float TopPadding = 8.0f);
	UDsText* MakeText(EDsTextRole Role, const FText& Text,
		EDsTextTone Tone = EDsTextTone::Default, bool bWrap = false);
	UDsButton* MakeButton(EDsButtonVariant Variant, EDsControlSize Size,
		const FText& Text, FName Icon = NAME_None);
	UImage* MakeChromeBox(float Width, float Height, float Radius,
		TFunction<FLinearColor(const UDsTheme&)> ColorGetter);
	void AddSwatchRow(const FString& Label,
		TFunction<FLinearColor(const UDsTheme&)> ColorGetter);

	// Section cards, in grid order. A builder may add more than one card.
	void BuildColorsSection();
	void BuildTypographySection();
	void BuildButtonsSection();
	void BuildInputsSection();
	void BuildTabsSection();
	void BuildTabbedPanelsSection();
	void BuildVerticalTabsSection();
	void BuildMetersSection();
	void BuildGlyphMetersSection();
	void BuildGlassSection();
	void BuildCardsSection();
	void BuildBadgesSection();
	void BuildIconsSection();
	void BuildTogglesSection();
	void BuildSlidersSection();
	void BuildOverlaysSection();
	void BuildEmptyStateSection();
	void BuildDragDropSection();
	void BuildStepperPaginationSection();
	void BuildLoadingSection();
	void BuildAvatarsSection();
	void BuildScrollbarsSection();

	/** Re-tints the chrome (root fill, swatches, skeletons) that isn't a Ds widget. */
	void RefreshChrome();

	void ApplyPresetChip(EDsThemePreset Preset);
	void ApplyPaletteChip(int32 PaletteIndex);
	void SetActiveThemeOnSubsystem(UDsTheme* Theme, TOptional<EDsThemePreset> Preset);

	UFUNCTION()
	void HandleThemeToggle(bool bIsChecked);
	UFUNCTION()
	void HandleCloseClicked();
	UFUNCTION()
	void HandleDemoTabChanged(int32 TabIndex);
	UFUNCTION()
	void HandleSideTabChanged(int32 TabIndex);
	UFUNCTION()
	void HandleTextAreaChanged(const FText& Text);
	UFUNCTION()
	void HandleChipDropped(UDsDropZone* Zone, FName ItemId, UDsDragChip* Chip);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> RootBorder;

	UPROPERTY(Transient)
	TObjectPtr<UDsScrollBox> Sections;

	/**
	 * The two ends of the header-to-page hop. Geometric navigation cannot make
	 * that jump on its own: the toggle sits at the far right of the header with
	 * nothing focusable directly beneath it, so a controller pressing down finds
	 * empty space and stops. Wiring the two explicitly is what a fixed header
	 * above a scrolling page costs.
	 */
	UPROPERTY(Transient)
	TObjectPtr<UDsToggle> HeaderThemeToggle;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> FirstPageControl;

	/** The wrapping grid of section cards inside the scroll box. */
	UPROPERTY(Transient)
	TObjectPtr<UWrapBox> CardGrid;

	/** The card BeginSection opened last; AddRow/AddWrapRow build into it. */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> CurrentSection;

	/** The tabbed-panels demo: DsTabs drives this switcher. */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> DemoTabPanels;

	/** The vertical-tabs demo: a side-nav DsTabs drives this switcher. */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> DemoSideTabPanels;

	/** The textarea demo's live character counter. */
	UPROPERTY(Transient)
	TObjectPtr<UDsText> TextAreaCounter;

	// The drag & drop demo's zones and their chip lists.
	UPROPERTY(Transient)
	TObjectPtr<UDsDropZone> BackpackZone;
	UPROPERTY(Transient)
	TObjectPtr<UDsDropZone> ChestZone;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> BackpackList;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ChestList;

	/** Lazily-built transient themes for the palette shelf, one per palette. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDsTheme>> PaletteThemeCache;

	/** Chrome elements re-tinted on theme change, with their token getters. */
	TArray<TPair<TWeakObjectPtr<UImage>, TFunction<FLinearColor(const UDsTheme&)>>> ColorBindings;

	/** Section titles re-tinted to text-secondary on theme change. */
	TArray<TWeakObjectPtr<UTextBlock>> SectionTitles;

	/** Each section's card, by its title, for ScrollGalleryToSection. */
	TArray<TPair<FString, TWeakObjectPtr<UWidget>>> SectionCards;

	/** Swatch hex read-outs, rewritten from their token getters on theme change. */
	TArray<TPair<TWeakObjectPtr<UDsText>, TFunction<FLinearColor(const UDsTheme&)>>> HexBindings;

	FDsThemeBinding ThemeBinding;
};
