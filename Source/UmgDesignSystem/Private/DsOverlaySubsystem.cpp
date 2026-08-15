// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsOverlaySubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Widgets/DsModal.h"
#include "Widgets/DsStack.h"
#include "Widgets/DsToast.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

namespace
{
	/** Above ordinary screens, below nothing else the plugin owns. */
	constexpr int32 ToastZOrder = 9000;
	constexpr int32 ModalZOrder = 9500;
}

// ---------------------------------------------------------------------------
// UDsOverlayHost
// ---------------------------------------------------------------------------

bool UDsOverlayHost::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}

	if (!WidgetTree)
	{
		return false;
	}

	Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("DsOverlayRoot"));
	WidgetTree->RootWidget = Root;

	ToastStack = WidgetTree->ConstructWidget<UDsStack>(UDsStack::StaticClass(), TEXT("DsToastStack"));
	ToastStack->SetOrientation(Orient_Vertical);
	ToastStack->Gap = EDsSpace::S2;

	if (UOverlaySlot* AddedSlot = Root->AddChildToOverlay(ToastStack))
	{
		// Top-right: out of the way of a centred HUD, and the corner players
		// already scan for notifications in every other application they use.
		AddedSlot->SetHorizontalAlignment(HAlign_Right);
		AddedSlot->SetVerticalAlignment(VAlign_Top);
		AddedSlot->SetPadding(FMargin(24.0f));
	}

	// The host itself must never eat input; only the toasts inside it do.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	return true;
}

#if WITH_EDITOR
const FText UDsOverlayHost::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

// ---------------------------------------------------------------------------
// UDsOverlaySubsystem
// ---------------------------------------------------------------------------

void UDsOverlaySubsystem::Deinitialize()
{
	DismissAllToasts();
	CloseModal(ActiveModal);

	if (Host)
	{
		Host->RemoveFromParent();
		Host = nullptr;
	}

	Super::Deinitialize();
}

UDsOverlayHost* UDsOverlaySubsystem::EnsureHost()
{
	if (Host && Host->IsInViewport())
	{
		return Host;
	}

	UGameInstance* GameInstance = GetGameInstance();
	APlayerController* PC = GameInstance ? GameInstance->GetFirstLocalPlayerController() : nullptr;
	if (!PC)
	{
		return nullptr;
	}

	Host = CreateWidget<UDsOverlayHost>(PC);
	if (Host)
	{
		Host->AddToViewport(ToastZOrder);
	}
	return Host;
}

UDsToast* UDsOverlaySubsystem::ShowToast(EDsSeverity Severity, FText Title, FText Message,
	float DurationSeconds)
{
	UDsOverlayHost* LocalHost = EnsureHost();
	UDsStack* Stack = LocalHost ? LocalHost->GetToastStack() : nullptr;
	if (!Stack || !LocalHost->WidgetTree)
	{
		return nullptr;
	}

	UDsToast* Toast = LocalHost->WidgetTree->ConstructWidget<UDsToast>(UDsToast::StaticClass());
	Toast->SetToast(Severity, Title, Message);

	// Newest at the top: a stack that grows downward pushes older messages out
	// of the reading position, which is the wrong way round for notifications.
	Stack->InsertChildAt(0, Toast);

	TWeakObjectPtr<UDsToast> WeakToast(Toast);
	// Bound with the toast captured, so its own dismiss button removes exactly
	// itself rather than triggering a sweep over every live toast.
	Toast->OnDismissedNative.AddWeakLambda(this, [this, WeakToast]()
		{
			DismissToast(WeakToast.Get());
		});

	LiveToasts.Add(Toast);

	if (DurationSeconds > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle,
				FTimerDelegate::CreateWeakLambda(this, [this, WeakToast]()
					{
						DismissToast(WeakToast.Get());
					}),
				DurationSeconds, false);
			ToastTimers.Add(WeakToast, Handle);
		}
	}

	return Toast;
}

void UDsOverlaySubsystem::DismissToast(UDsToast* Toast)
{
	if (!Toast)
	{
		return;
	}

	if (FTimerHandle* Handle = ToastTimers.Find(Toast))
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(*Handle);
		}
		ToastTimers.Remove(Toast);
	}

	Toast->RemoveFromParent();
	LiveToasts.Remove(Toast);
}

void UDsOverlaySubsystem::DismissAllToasts()
{
	// Copy first: dismissing mutates LiveToasts.
	TArray<TObjectPtr<UDsToast>> Copy = LiveToasts;
	for (UDsToast* Toast : Copy)
	{
		DismissToast(Toast);
	}
}

UDsModal* UDsOverlaySubsystem::ShowConfirm(FText Title, FText Message, FText ConfirmText,
	FText CancelText, EDsButtonVariant ConfirmVariant)
{
	UGameInstance* GameInstance = GetGameInstance();
	APlayerController* PC = GameInstance ? GameInstance->GetFirstLocalPlayerController() : nullptr;
	if (!PC)
	{
		return nullptr;
	}

	// One modal at a time: stacking dialogs is almost always a bug, and the
	// second one would sit behind the first one's scrim anyway.
	CloseModal(ActiveModal);

	UUserWidget* Wrapper = CreateWidget<UUserWidget>(PC, UUserWidget::StaticClass());
	if (!Wrapper || !Wrapper->WidgetTree)
	{
		return nullptr;
	}

	UDsModal* Modal = Wrapper->WidgetTree->ConstructWidget<UDsModal>(UDsModal::StaticClass());
	Modal->ConfirmVariant = ConfirmVariant;
	Modal->SetModal(Title, Message, ConfirmText, CancelText);
	Wrapper->WidgetTree->RootWidget = Modal;

	Wrapper->AddToViewport(ModalZOrder);
	ActiveModal = Modal;
	ModalWrapper = Wrapper;

	TWeakObjectPtr<UDsModal> WeakModal(Modal);
	const auto Close = [this, WeakModal]() { CloseModal(WeakModal.Get()); };
	Modal->OnConfirmedNative.AddWeakLambda(this, Close);
	Modal->OnCancelledNative.AddWeakLambda(this, Close);

	// Focus the affirmative action so a controller can answer immediately.
	Modal->FocusConfirm();
	return Modal;
}

void UDsOverlaySubsystem::CloseModal(UDsModal* Modal)
{
	if (!Modal || Modal != ActiveModal)
	{
		return;
	}

	if (ModalWrapper)
	{
		ModalWrapper->RemoveFromParent();
		ModalWrapper = nullptr;
	}
	ActiveModal = nullptr;
}


#undef LOCTEXT_NAMESPACE
