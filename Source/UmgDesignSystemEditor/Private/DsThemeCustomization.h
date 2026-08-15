// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

class IDetailLayoutBuilder;
class IPropertyUtilities;
class UDsTheme;

/**
 * The theme asset's details panel.
 *
 * Three things a plain property grid cannot do, and that a design system needs:
 *
 *  - A **contrast report**. Every text-on-surface and ink-on-accent pair in the
 *    palette, scored against WCAG 2.1 and updated live as you drag a colour.
 *    Getting this wrong is the single most common way a re-skin becomes
 *    unreadable, and it is invisible until someone complains.
 *  - **Inheritance at a glance**: which tokens this theme authors versus
 *    inherits, and a way to drop back to the parent.
 *  - The **design-token pipeline**: import and export W3C DTCG JSON, or emit
 *    CSS custom properties for a companion web build.
 */
class FDsThemeCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	FDsThemeCustomization() = default;
	virtual ~FDsThemeCustomization() override;

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	void BuildContrastReport(IDetailLayoutBuilder& DetailBuilder, UDsTheme& Theme);
	void BuildInheritanceSummary(IDetailLayoutBuilder& DetailBuilder, UDsTheme& Theme);
	void BuildTokenPipeline(IDetailLayoutBuilder& DetailBuilder, UDsTheme& Theme);

	/** One "Foreground on Background" row with its ratio and verdict. */
	void AddContrastRow(class IDetailCategoryBuilder& Category, const FText& Label,
		FLinearColor Foreground, FLinearColor Background, float RequiredRatio);

	FReply ExportTokens(UDsTheme* Theme, bool bCss);
	FReply ImportTokens(UDsTheme* Theme);

	TWeakPtr<IPropertyUtilities> PropertyUtilities;
	FDelegateHandle ThemeChangedHandle;
};
