// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsGalleryTab.h"

#include "Blueprint/UserWidget.h"
#include "Editor.h"
#include "Framework/Docking/TabManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/DsGalleryWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystemEditor"

const FName FDsGalleryTab::TabId(TEXT("DsGallery"));

namespace
{
	/**
	 * Keeps the gallery widget alive for as long as the tab is open. A
	 * UUserWidget built outside a viewport has no other referencer, so without
	 * a strong pointer the next GC would collect it mid-session.
	 */
	TStrongObjectPtr<UDsGalleryWidget> GGalleryWidget;
}

void FDsGalleryTab::Register()
{
	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(TabId, FOnSpawnTab::CreateStatic(&FDsGalleryTab::Spawn))
		.SetDisplayName(LOCTEXT("GalleryTabTitle", "Design System"))
		.SetTooltipText(LOCTEXT("GalleryTabTooltip",
			"Every Ds widget in every variant, the icon set, and the palette shelf."))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Viewports"));
}

void FDsGalleryTab::Unregister()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TabId);
	}
	GGalleryWidget.Reset();
}

TSharedRef<SDockTab> FDsGalleryTab::Spawn(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab);

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		// Between world transitions there is nothing to build against; say so
		// rather than opening an empty tab that looks broken.
		Tab->SetContent(
			SNew(SBorder)
			.Padding(16.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("GalleryNoWorld",
					"No editor world available yet - reopen this tab once a level is loaded."))
			]);
		return Tab;
	}

	GGalleryWidget.Reset(CreateWidget<UDsGalleryWidget>(World));
	if (!GGalleryWidget.IsValid())
	{
		Tab->SetContent(
			SNew(SBorder)
			.Padding(16.0f)
			[
				SNew(STextBlock).Text(LOCTEXT("GalleryFailed", "The gallery widget failed to build."))
			]);
		return Tab;
	}

	// Closing the tab drops the widget: the gallery holds transient palette
	// themes, and leaving them rooted across sessions would leak them.
	Tab->SetOnTabClosed(SDockTab::FOnTabClosedCallback::CreateLambda(
		[](TSharedRef<SDockTab>) { GGalleryWidget.Reset(); }));

	Tab->SetContent(GGalleryWidget->TakeWidget());
	return Tab;
}

#undef LOCTEXT_NAMESPACE
