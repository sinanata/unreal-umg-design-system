// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Modules/ModuleManager.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "DsThemeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "Widgets/DsGalleryWidget.h"
#include "Widgets/SWindow.h"

DEFINE_LOG_CATEGORY_STATIC(LogUmgDesignSystem, Log, All);

class FUmgDesignSystemModule : public IModuleInterface
{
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
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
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
}
