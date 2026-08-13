// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateTypes.h"
#include "DsTypes.h"
#include "DsStyleLibrary.generated.h"

class UDsTheme;

/**
 * Blueprint access to the theme and the style builders, for styling STOCK
 * UMG widgets (or your own) with design-system looks - the escape hatch for
 * everything the Ds widgets don't cover.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsStyleLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The theme Ds widgets resolve in this context. Never null. */
	UFUNCTION(BlueprintPure, Category = "Design System|Theme",
		meta = (WorldContext = "WorldContextObject"))
	static const UDsTheme* GetResolvedTheme(const UObject* WorldContextObject);

	/** Design-system button style for a stock UMG Button. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FButtonStyle MakeButtonStyle(const UDsTheme* Theme, EDsButtonVariant Variant,
		bool bIconOnly = false);

	/** Design-system text style for a role and tone. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FTextBlockStyle MakeTextStyle(const UDsTheme* Theme, EDsTextRole Role,
		EDsTextTone Tone = EDsTextTone::Default);

	/** Design-system editable-text-box style. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FEditableTextBoxStyle MakeTextBoxStyle(const UDsTheme* Theme);

	/** Design-system slider style. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FSliderStyle MakeSliderStyle(const UDsTheme* Theme);

	/** Design-system progress-bar style. */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FProgressBarStyle MakeProgressBarStyle(const UDsTheme* Theme,
		EDsAccent Accent = EDsAccent::Primary);

	/** Rounded surface brush (cards, panels). */
	UFUNCTION(BlueprintPure, Category = "Design System|Styles")
	static FSlateBrush MakeCardBrush(const UDsTheme* Theme, bool bElevated = false);
};
