// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Modules/ModuleManager.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "DsFocus.h"
#include "DsInputDevice.h"
#include "DsLog.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "DsThemeSubsystem.h"
#include "DsTokenIO.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "Widgets/DsButton.h"
#include "Widgets/DsGalleryWidget.h"
#include "Widgets/SWindow.h"

// Defined here, declared in DsLog.h - that header explains why they are not
// DEFINE_LOG_CATEGORY_STATIC in each file.
DEFINE_LOG_CATEGORY(LogUmgDesignSystem);
DEFINE_LOG_CATEGORY(LogDsTheme);
DEFINE_LOG_CATEGORY(LogDsIcons);
DEFINE_LOG_CATEGORY(LogDsTokens);

class FUmgDesignSystemModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// One Slate pre-processor for the whole system, so DsInputPrompt can
		// follow the player without every prompt watching input itself.
		FDsInputDevice::Register();
	}

	virtual void ShutdownModule() override
	{
		FDsInputDevice::Unregister();
		FDsStyleCache::Flush();
	}
};

IMPLEMENT_MODULE(FUmgDesignSystemModule, UmgDesignSystem)

// ---------------------------------------------------------------------------
// Ds.Gallery - toggle the living style guide over the current game viewport.
// ---------------------------------------------------------------------------

namespace
{
	struct FDsGalleryState
	{
		TWeakObjectPtr<UDsGalleryWidget> Widget;
		TWeakObjectPtr<APlayerController> PlayerController;
		bool bHadMouseCursor = false;
	};

	TMap<TWeakObjectPtr<UWorld>, FDsGalleryState> GOpenGalleries;

	void CloseGallery(TWeakObjectPtr<UWorld> WorldKey)
	{
		FDsGalleryState State;
		if (!GOpenGalleries.RemoveAndCopyValue(WorldKey, State))
		{
			return;
		}

		if (UDsGalleryWidget* Widget = State.Widget.Get())
		{
			Widget->RemoveFromParent();
		}

		if (APlayerController* PC = State.PlayerController.Get())
		{
			PC->SetShowMouseCursor(State.bHadMouseCursor);
			if (!State.bHadMouseCursor)
			{
				// The cursor was hidden before, so the game very likely ran in
				// game-only input; hand input back to it.
				PC->SetInputMode(FInputModeGameOnly());
			}
		}
	}

	void OpenGallery(UWorld* World, const TArray<FString> Args, int32 RetriesLeft);

	void ToggleGallery(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || !World->IsGameWorld())
		{
			UE_LOG(LogUmgDesignSystem, Warning,
				TEXT("Ds.Gallery needs a running game world (use it during PIE or in a build)."));
			return;
		}

		const TWeakObjectPtr<UWorld> WorldKey = World;
		if (const FDsGalleryState* Existing = GOpenGalleries.Find(WorldKey))
		{
			if (Existing->Widget.IsValid())
			{
				CloseGallery(WorldKey);
				return;
			}
			GOpenGalleries.Remove(WorldKey);
		}

		// Startup scripts (-ExecCmds) can run before the game viewport and the
		// local player exist; wait for them instead of silently doing nothing.
		OpenGallery(World, Args, /*RetriesLeft*/ 40);
	}

	void OpenGallery(UWorld* World, const TArray<FString> Args, int32 RetriesLeft)
	{
		if (!World)
		{
			return;
		}

		const UGameInstance* GameInstance = World->GetGameInstance();
		APlayerController* PC = World->GetFirstPlayerController();
		const bool bViewportReady = GameInstance && GameInstance->GetGameViewportClient() != nullptr;
		if (!bViewportReady || !PC)
		{
			if (RetriesLeft > 0)
			{
				FTimerHandle RetryTimer;
				TWeakObjectPtr<UWorld> WeakWorld = World;
				World->GetTimerManager().SetTimer(RetryTimer,
					FTimerDelegate::CreateLambda([WeakWorld, Args, RetriesLeft]()
						{
							OpenGallery(WeakWorld.Get(), Args, RetriesLeft - 1);
						}), 0.25f, false);
			}
			else
			{
				UE_LOG(LogUmgDesignSystem, Warning,
					TEXT("Ds.Gallery gave up waiting for a game viewport and local player."));
			}
			return;
		}

		const TWeakObjectPtr<UWorld> WorldKey = World;
		UDsGalleryWidget* Widget = PC
			? CreateWidget<UDsGalleryWidget>(PC)
			: CreateWidget<UDsGalleryWidget>(World);
		if (!Widget)
		{
			return;
		}

		Widget->OnCloseRequested.BindLambda([WorldKey]() { CloseGallery(WorldKey); });
		Widget->AddToViewport(1000);
		UE_LOG(LogUmgDesignSystem, Verbose,
			TEXT("Gallery opened: InViewport=%d Root=%s Viewport=%s World=%s"),
			Widget->IsInViewport() ? 1 : 0,
			*GetNameSafe(Widget->WidgetTree ? ToRawPtr(Widget->WidgetTree->RootWidget) : nullptr),
			*GetNameSafe(GameInstance->GetGameViewportClient()),
			*GetNameSafe(World));

		// "Ds.Gallery light" opens on the built-in light palette.
		if (Args.ContainsByPredicate(
			[](const FString& A) { return A.Equals(TEXT("light"), ESearchCase::IgnoreCase); }))
		{
			if (UDsThemeSubsystem* Themes = World->GetGameInstance()->GetSubsystem<UDsThemeSubsystem>())
			{
				Themes->SetActiveThemePreset(EDsThemePreset::Light);
			}
		}

		// "Ds.Gallery end" opens scrolled to the last section.
		if (Args.ContainsByPredicate(
			[](const FString& A) { return A.Equals(TEXT("end"), ESearchCase::IgnoreCase); }))
		{
			Widget->ScrollGalleryToEnd();
		}

		// "Ds.Gallery at:glass" opens scrolled to the section whose title has
		// that in it - the layout has to exist first, so it is asked a moment on.
		for (const FString& Arg : Args)
		{
			if (Arg.StartsWith(TEXT("at:"), ESearchCase::IgnoreCase))
			{
				const FString Section = Arg.RightChop(3);
				TWeakObjectPtr<UDsGalleryWidget> WeakWidget = Widget;
				FTimerHandle ScrollTimer;
				World->GetTimerManager().SetTimer(ScrollTimer, FTimerDelegate::CreateLambda([WeakWidget, Section]()
					{
						if (UDsGalleryWidget* Gallery = WeakWidget.Get())
						{
							if (!Gallery->ScrollGalleryToSection(Section))
							{
								UE_LOG(LogUmgDesignSystem, Warning,
									TEXT("Ds.Gallery has no section with '%s' in its title."), *Section);
							}
						}
					}), 0.5f, false);
				break;
			}
		}

		// Any other argument is tried as a palette-shelf name ("Ds.Gallery tokyo").
		for (const FString& Arg : Args)
		{
			if (Widget->ApplyPaletteByName(Arg))
			{
				break;
			}
		}

		FDsGalleryState State;
		State.Widget = Widget;
		State.PlayerController = PC;
		if (PC)
		{
			State.bHadMouseCursor = PC->bShowMouseCursor;
			PC->SetShowMouseCursor(true);
			// Focus has to be handed to a real control, and it has to be handed
			// over through the input mode. Without a widget to focus,
			// SetInputMode parks focus on the viewport, SViewport swallows
			// navigation as game input, and the gallery is inert until a mouse
			// click moves focus into it. Setting focus directly is not enough
			// either: the input mode applies its own focus later in the frame
			// and would take it straight back.
			const TSharedRef<SWidget> Root = Widget->TakeWidget();
			const TSharedPtr<SWidget> FirstControl = DsFocus::FindFirstControl(Root);
			if (!FirstControl.IsValid())
			{
				UE_LOG(LogUmgDesignSystem, Warning,
					TEXT("Ds.Gallery found no focusable control to open on."));
			}

			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			InputMode.SetWidgetToFocus(FirstControl.IsValid() ? FirstControl : Root);
			PC->SetInputMode(InputMode);
		}
		GOpenGalleries.Add(WorldKey, State);

		// "Ds.Gallery shot" captures Saved/Screenshots/DsGallery.png (with UI)
		// once the gallery has painted - handy for docs. "shotquit" also exits,
		// for unattended captures.
		const bool bShot = Args.ContainsByPredicate(
			[](const FString& A) { return A.Equals(TEXT("shot"), ESearchCase::IgnoreCase) || A.Equals(TEXT("shotquit"), ESearchCase::IgnoreCase); });
		const bool bQuitAfterShot = Args.ContainsByPredicate(
			[](const FString& A) { return A.Equals(TEXT("shotquit"), ESearchCase::IgnoreCase); });
		if (bShot)
		{
			FTimerHandle ShotTimer;
			World->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateLambda([WorldKey]()
				{
					// Slate's own window capture composites the UI reliably;
					// FScreenshotRequest's ShowUI path does not in -game.
					if (FSlateApplication::IsInitialized())
					{
						TSharedPtr<SWindow> Window = FSlateApplication::Get().GetActiveTopLevelWindow();
						TArray<FColor> Pixels;
						FIntVector Size(0, 0, 0);
						if (Window.IsValid() &&
							FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Pixels, Size))
						{
							for (FColor& Pixel : Pixels)
							{
								Pixel.A = 255;
							}
							TArray64<uint8> Png;
							FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Pixels, Png);
							const FString Path = FPaths::ScreenShotDir() / TEXT("DsGallery.png");
							FFileHelper::SaveArrayToFile(Png, *Path);
							UE_LOG(LogUmgDesignSystem, Display, TEXT("Gallery screenshot saved to %s"), *Path);
						}
					}
				}), 2.0f, false);

			if (bQuitAfterShot)
			{
				FTimerHandle QuitTimer;
				World->GetTimerManager().SetTimer(QuitTimer, FTimerDelegate::CreateLambda([]()
					{
						FPlatformMisc::RequestExit(false);
					}), 4.0f, false);
			}
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GDsGalleryCommand(
		TEXT("Ds.Gallery"),
		TEXT("Toggle the UMG Design System gallery: every widget, every variant, plus a live dark/light switch."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ToggleGallery));


	// -----------------------------------------------------------------------
	// Ds.Tokens.Export / Ds.Tokens.Import - the W3C design-token pipeline.
	// -----------------------------------------------------------------------

	void ExportTokens(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogUmgDesignSystem, Warning,
				TEXT("Usage: Ds.Tokens.Export <path.json|path.css>"));
			return;
		}

		const UDsTheme* Theme = UDsTheme::Resolve(World);
		FDsTokenIO::ExportToFile(*Theme, FPaths::ConvertRelativePathToFull(Args[0]));
	}

	void ImportTokens(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogUmgDesignSystem, Warning, TEXT("Usage: Ds.Tokens.Import <path.json>"));
			return;
		}

		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UDsThemeSubsystem* Themes = GameInstance
			? GameInstance->GetSubsystem<UDsThemeSubsystem>()
			: nullptr;
		if (!Themes)
		{
			UE_LOG(LogUmgDesignSystem, Warning,
				TEXT("Ds.Tokens.Import needs a running game world; use the theme asset's ")
				TEXT("details panel in the editor instead."));
			return;
		}

		// Import onto a transient child of whatever is active, so the command
		// never edits an asset on disk and can be undone by swapping back.
		UDsTheme* Target = NewObject<UDsTheme>(GameInstance, NAME_None, RF_Transient);
		Target->Parent = const_cast<UDsTheme*>(UDsTheme::Resolve(World));
		Target->MaterializeFromParent();

		TArray<FString> Problems;
		if (FDsTokenIO::ImportFromFile(*Target, FPaths::ConvertRelativePathToFull(Args[0]), Problems))
		{
			Themes->SetActiveTheme(Target);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GDsTokensExportCommand(
		TEXT("Ds.Tokens.Export"),
		TEXT("Write the active theme as W3C design tokens (.json) or CSS custom properties (.css)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExportTokens));

	FAutoConsoleCommandWithWorldAndArgs GDsTokensImportCommand(
		TEXT("Ds.Tokens.Import"),
		TEXT("Apply a W3C design-token document onto a transient copy of the active theme."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ImportTokens));

	// -----------------------------------------------------------------------
	// Ds.Bench - makes the performance claims falsifiable.
	// -----------------------------------------------------------------------

	void RunBenchmark(const TArray<FString>& Args, UWorld* World)
	{
		const int32 Count = Args.Num() > 0 ? FMath::Max(FCString::Atoi(*Args[0]), 1) : 500;

		UWidgetTree* Tree = NewObject<UWidgetTree>(GetTransientPackage());
		Tree->AddToRoot();

		const UDsTheme* Theme = UDsTheme::Resolve(World);
		FDsStyleCache::Flush();
		FDsStyleCache::ResetStats();

		// 1) Construction: build N buttons and take their Slate widgets.
		TArray<UDsButton*> Buttons;
		Buttons.Reserve(Count);
		const double ConstructStart = FPlatformTime::Seconds();
		for (int32 Index = 0; Index < Count; ++Index)
		{
			UDsButton* Button = Tree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
			Button->Variant = static_cast<EDsButtonVariant>(Index % 5);
			Button->Size = static_cast<EDsControlSize>(Index % 3);
			Button->SetText(FText::AsNumber(Index));
			Button->TakeWidget();
			Buttons.Add(Button);
		}
		const double ConstructMs = (FPlatformTime::Seconds() - ConstructStart) * 1000.0;

		int32 HitsAfterConstruct = 0, MissesAfterConstruct = 0;
		FDsStyleCache::GetStats(HitsAfterConstruct, MissesAfterConstruct);

		// 2) Restyle: the cost a theme swap pays, per widget on screen.
		const double RestyleStart = FPlatformTime::Seconds();
		FDsThemeEvents::Broadcast();
		const double RestyleMs = (FPlatformTime::Seconds() - RestyleStart) * 1000.0;

		int32 Hits = 0, Misses = 0;
		FDsStyleCache::GetStats(Hits, Misses);

		UE_LOG(LogUmgDesignSystem, Display, TEXT("Ds.Bench (%d widgets, theme '%s')"),
			Count, *GetNameSafe(Theme));
		UE_LOG(LogUmgDesignSystem, Display,
			TEXT("  construct   %8.2f ms total   %6.4f ms/widget"), ConstructMs, ConstructMs / Count);
		UE_LOG(LogUmgDesignSystem, Display,
			TEXT("  restyle     %8.2f ms total   %6.4f ms/widget"), RestyleMs, RestyleMs / Count);
		UE_LOG(LogUmgDesignSystem, Display,
			TEXT("  style cache %d live entries, %d hits / %d misses (%.1f%% hit rate)"),
			FDsStyleCache::Num(), Hits, Misses,
			(Hits + Misses) > 0 ? 100.0f * Hits / (Hits + Misses) : 0.0f);
		UE_LOG(LogUmgDesignSystem, Display,
			TEXT("  a shared style is built once per (theme, variant); %d widgets needed %d builds."),
			Count, MissesAfterConstruct);

		for (UDsButton* Button : Buttons)
		{
			Button->ReleaseSlateResources(true);
		}
		Tree->RemoveFromRoot();
	}

	FAutoConsoleCommandWithWorldAndArgs GDsBenchCommand(
		TEXT("Ds.Bench"),
		TEXT("Time construction and restyle for N Ds widgets (default 500) and report style-cache stats."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunBenchmark));
}
