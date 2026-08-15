// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DsTypes.h"
#include "DsOverlaySubsystem.generated.h"

class UDsModal;
class UDsStack;
class UDsToast;
class UOverlay;

/**
 * The viewport-level container the overlay subsystem keeps for toasts.
 *
 * Built in C++ like the gallery, so the plugin still ships no content assets.
 * Not meant to be placed by hand - the subsystem creates exactly one per game
 * instance and adds it above normal UI.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsOverlayHost : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

#if WITH_EDITOR
	/**
	 * Plumbing rather than a placeable widget, but it still declares the
	 * system's palette category: everything the plugin ships answers this the
	 * same way, and an exception is the thing a future reader trips over.
	 */
	virtual const FText GetPaletteCategory() override;
#endif

	/** The top-right column toasts stack into, newest at the top. */
	UDsStack* GetToastStack() const { return ToastStack; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> Root;

	UPROPERTY(Transient)
	TObjectPtr<UDsStack> ToastStack;
};

/**
 * Shows modals and toasts without every screen re-solving where they go.
 *
 * The two overlay patterns the gallery has demonstrated since 0.1, promoted to
 * an API. Toasts stack in one host and time themselves out; modals go straight
 * to the viewport at a z-order above everything else, take focus, and hand it
 * back when they close.
 *
 *     UDsOverlaySubsystem* Overlays = GetGameInstance()->GetSubsystem<UDsOverlaySubsystem>();
 *     Overlays->ShowToast(EDsSeverity::Success, LOCTEXT("Saved", "Progress saved"));
 *     Overlays->ShowConfirm(LOCTEXT("LeaveTitle", "Leave the match?"), ...);
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsOverlaySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/**
	 * Stack a transient message. Duration <= 0 keeps it until dismissed.
	 * Returns the widget so a caller can hold it, though most will not need to.
	 */
	UFUNCTION(BlueprintCallable, Category = "Design System|Overlays")
	UDsToast* ShowToast(EDsSeverity Severity, FText Title, FText Message,
		float DurationSeconds = 4.0f);

	/** Remove a toast early. Safe to call on one that already timed out. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Overlays")
	void DismissToast(UDsToast* Toast);

	UFUNCTION(BlueprintCallable, Category = "Design System|Overlays")
	void DismissAllToasts();

	/**
	 * A confirmation dialog over the whole screen. The returned modal carries
	 * OnConfirmed and OnCancelled; both close it, so a caller only binds what
	 * it cares about.
	 */
	UFUNCTION(BlueprintCallable, Category = "Design System|Overlays")
	UDsModal* ShowConfirm(FText Title, FText Message, FText ConfirmText, FText CancelText,
		EDsButtonVariant ConfirmVariant = EDsButtonVariant::Primary);

	/** Close a modal opened through ShowConfirm. */
	UFUNCTION(BlueprintCallable, Category = "Design System|Overlays")
	void CloseModal(UDsModal* Modal);

	/** The modal currently on screen, if any. */
	UFUNCTION(BlueprintPure, Category = "Design System|Overlays")
	UDsModal* GetActiveModal() const { return ActiveModal; }

private:
	/** Creates the toast host on first use and adds it to the viewport. */
	UDsOverlayHost* EnsureHost();

	UPROPERTY(Transient)
	TObjectPtr<UDsOverlayHost> Host;

	UPROPERTY(Transient)
	TObjectPtr<UDsModal> ActiveModal;

	/** The viewport widget the modal lives inside; removing it closes the modal. */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ModalWrapper;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDsToast>> LiveToasts;

	/** One timer per toast, so dismissing early cancels only that one. */
	TMap<TWeakObjectPtr<UDsToast>, FTimerHandle> ToastTimers;
};
