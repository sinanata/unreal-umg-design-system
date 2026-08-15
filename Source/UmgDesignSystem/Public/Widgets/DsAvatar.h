// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "DsAvatar.generated.h"

class SBorder;
class SBox;
class SImage;
class STextBlock;
class UTexture2D;

/**
 * A player or entity portrait: a circular frame carrying either an image or
 * initials, with an optional presence dot and an optional rarity ring.
 *
 * The gallery has demonstrated this shape since 0.1; it ships as a widget
 * because every social, party, leaderboard, and inventory screen rebuilds it
 * otherwise - each time with its own idea of what "online" green means.
 *
 * No portrait texture is bundled: the initials form is the zero-asset default,
 * which is also the right fallback while a real avatar streams in.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsAvatar : public UWidget
{
	GENERATED_BODY()

public:
	/** Shown when Image is unset. Two characters read best. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Initials;

	/** Optional portrait. Supply your own; the plugin ships no textures. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	TObjectPtr<UTexture2D> Image;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Medium;

	/** Status dot on the lower-right edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsPresence Presence = EDsPresence::None;

	/** Ring the frame in a rarity color - party leader, legendary pet, and so on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bRarityRing = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (EditCondition = "bRarityRing"))
	EDsRarity Rarity = EDsRarity::Common;

	/** Announced instead of the initials, which read as nonsense aloud. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetInitials(FText InInitials);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetImage(UTexture2D* InImage);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetPresence(EDsPresence InPresence);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetRarity(EDsRarity InRarity, bool bInShowRing = true);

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

	/** Diameter for the current size preset, density-scaled. */
	float GetDiameter(const UDsTheme& Theme) const;

	// Slate reads these by pointer; the members outlive the widgets.
	FSlateBrush FrameBrush;
	FSlateBrush PortraitBrush;
	FSlateBrush PresenceBrush;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SBorder> MyFrame;
	TSharedPtr<STextBlock> MyInitials;
	TSharedPtr<SImage> MyPortrait;
	TSharedPtr<SBox> MyPresenceBox;
	TSharedPtr<SImage> MyPresence;

	FDsThemeBinding ThemeBinding;
};
