// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Modules/ModuleManager.h"

#include "DsGalleryTab.h"
#include "DsThemeCustomization.h"
#include "PropertyEditorModule.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystemEditor"

/**
 * Editor-side of the design system.
 *
 * The runtime module deliberately knows nothing about the editor, which is
 * what lets it ship to a console build untouched. Everything that only makes
 * sense with an editor open - the gallery dock tab, the theme details panel
 * with its contrast checker, the design-token import and export - lives here.
 */
class FUmgDesignSystemEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FDsGalleryTab::Register();

		FPropertyEditorModule& PropertyModule =
			FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.RegisterCustomClassLayout(
			TEXT("DsTheme"),
			FOnGetDetailCustomizationInstance::CreateStatic(&FDsThemeCustomization::MakeInstance));
		PropertyModule.NotifyCustomizationModuleChanged();
	}

	virtual void ShutdownModule() override
	{
		FDsGalleryTab::Unregister();

		if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
		{
			FPropertyEditorModule& PropertyModule =
				FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
			PropertyModule.UnregisterCustomClassLayout(TEXT("DsTheme"));
		}
	}
};

IMPLEMENT_MODULE(FUmgDesignSystemEditorModule, UmgDesignSystemEditor)

#undef LOCTEXT_NAMESPACE
