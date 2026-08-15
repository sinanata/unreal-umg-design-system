// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"

class UDsTheme;

/**
 * The design-token pipeline: read and write a theme as
 * [W3C DTCG](https://tr.designtokens.org/format/) JSON, or emit it as CSS
 * custom properties.
 *
 * This is what makes the system interoperable rather than merely
 * configurable. A designer exports from Figma through Tokens Studio, the
 * result imports here, and the palette a game ships with is the same one the
 * marketing site uses - without anyone retyping sixty hex values.
 *
 * Two console commands wrap it, available wherever the runtime module is:
 *
 *     Ds.Tokens.Export <path.json> [css]
 *     Ds.Tokens.Import <path.json>
 *
 * Import is deliberately additive-by-key: tokens present in the file are
 * applied and marked as overridden, tokens absent are left alone. A partial
 * file from a designer who only changed the brand colour does exactly that.
 */
struct UMGDESIGNSYSTEM_API FDsTokenIO
{
	/** Serializes a theme to a DTCG token document. */
	static FString ExportToJson(const UDsTheme& Theme);

	/** Serializes a theme to CSS custom properties, for a companion web build. */
	static FString ExportToCss(const UDsTheme& Theme, const FString& Selector = TEXT(":root"));

	/**
	 * Applies a DTCG document onto a theme. Returns the number of tokens
	 * applied, and appends a human-readable line per problem to OutProblems -
	 * a token file is authored by hand often enough that silent failure is the
	 * wrong behaviour.
	 */
	static int32 ImportFromJson(UDsTheme& Theme, const FString& Json, TArray<FString>& OutProblems);

	/** File wrappers. Both log what they did. */
	static bool ExportToFile(const UDsTheme& Theme, const FString& Path);
	static bool ImportFromFile(UDsTheme& Theme, const FString& Path, TArray<FString>& OutProblems);

	/** "#RRGGBB" or "#RRGGBBAA" to linear. Returns false on a malformed string. */
	static bool ParseHexColor(const FString& In, FLinearColor& OutColor);

	/** Linear to "#RRGGBB", or "#RRGGBBAA" when the color carries alpha. */
	static FString ToHexColor(const FLinearColor& In);
};
