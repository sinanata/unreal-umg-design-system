// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsWorldMarkerLayer.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "DsMotion.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Layout/SConstraintCanvas.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

namespace DsWorldMarker
{
	/** A marker asked to move further than this in one step has been cut to, not carried: it lands. */
	constexpr double SnapDistance = 420.0;

	/** How far past the layer's edge a point is thrown along its bearing before it is brought back to the edge. */
	constexpr double FarAway = 100000.0;
}

TSharedRef<SWidget> UDsWorldMarkerLayer::RebuildWidget()
{
	const TSharedRef<SWidget> Widget = Super::RebuildWidget();

	// The layer steps itself: a marker that waited for somebody else's tick
	// would be a frame behind the camera it is projected through.
	if (MyCanvas.IsValid() && !IsDesignTime())
	{
		TickHandle = MyCanvas->RegisterActiveTimer(0.0f,
			FWidgetActiveTimerDelegate::CreateUObject(this, &UDsWorldMarkerLayer::HandleActiveTimer));
	}

	return Widget;
}

void UDsWorldMarkerLayer::ReleaseSlateResources(bool bReleaseChildren)
{
	if (MyCanvas.IsValid() && TickHandle.IsValid())
	{
		MyCanvas->UnRegisterActiveTimer(TickHandle.ToSharedRef());
	}
	TickHandle.Reset();

	Super::ReleaseSlateResources(bReleaseChildren);
}

EActiveTimerReturnType UDsWorldMarkerLayer::HandleActiveTimer(double, float InDeltaTime)
{
	UpdateMarkers(InDeltaTime);
	return EActiveTimerReturnType::Continue;
}

FDsWorldMarkerEntry* UDsWorldMarkerLayer::FindMarker(const UWidget* Content)
{
	return Markers.FindByPredicate([Content](const FDsWorldMarkerEntry& Entry) { return Entry.Content == Content; });
}

const FDsWorldMarkerEntry* UDsWorldMarkerLayer::FindMarker(const UWidget* Content) const
{
	return Markers.FindByPredicate([Content](const FDsWorldMarkerEntry& Entry) { return Entry.Content == Content; });
}

void UDsWorldMarkerLayer::AddMarker(UWidget* Content, const FDsWorldMarkerSettings& Settings)
{
	if (Content == nullptr)
	{
		return;
	}

	if (FDsWorldMarkerEntry* Existing = FindMarker(Content))
	{
		Existing->Settings = Settings;
	}
	else
	{
		FDsWorldMarkerEntry& Entry = Markers.AddDefaulted_GetRef();
		Entry.Content = Content;
		Entry.Settings = Settings;
	}

	// On the canvas, sized to itself and hung by the point its settings name.
	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Content->Slot);
	if (CanvasSlot == nullptr || Content->GetParent() != this)
	{
		CanvasSlot = AddChildToCanvas(Content);
	}

	if (CanvasSlot != nullptr)
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CanvasSlot->SetAutoSize(true);
		CanvasSlot->SetAlignment(Settings.Alignment);
	}

	// Hidden until it is given somewhere to be: a marker at the layer's corner
	// for a frame is the first thing anybody would see of it.
	const FDsWorldMarkerEntry* Entry = FindMarker(Content);
	if (Entry != nullptr && !Entry->bShown)
	{
		Content->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UDsWorldMarkerLayer::RemoveMarker(UWidget* Content)
{
	const int32 Index = Markers.IndexOfByPredicate(
		[Content](const FDsWorldMarkerEntry& Entry) { return Entry.Content == Content; });
	if (Index == INDEX_NONE)
	{
		return;
	}

	Markers.RemoveAt(Index);
	if (Content != nullptr && Content->GetParent() == this)
	{
		RemoveChild(Content);
	}
}

void UDsWorldMarkerLayer::SetMarkerLocation(UWidget* Content, FVector WorldLocation)
{
	if (FDsWorldMarkerEntry* Entry = FindMarker(Content))
	{
		Entry->WorldLocation = WorldLocation;
	}
}

void UDsWorldMarkerLayer::SetMarkerShown(UWidget* Content, bool bShown)
{
	FDsWorldMarkerEntry* Entry = FindMarker(Content);
	if (Entry == nullptr || Entry->bShown == bShown)
	{
		return;
	}

	Entry->bShown = bShown;

	// Shown again, it arrives where its target is. Gliding in from wherever it
	// was last drawn would be a marker crossing the screen to get to its place.
	if (bShown)
	{
		Entry->bPlaced = false;
		Entry->Velocity = FVector2D::ZeroVector;
	}
	else if (Entry->Content != nullptr && Entry->Content->GetVisibility() != ESlateVisibility::Collapsed)
	{
		Entry->Content->SetVisibility(ESlateVisibility::Collapsed);
		Entry->State.bOnScreen = false;
	}
}

void UDsWorldMarkerLayer::SetMarkerSettings(UWidget* Content, const FDsWorldMarkerSettings& Settings)
{
	FDsWorldMarkerEntry* Entry = FindMarker(Content);
	if (Entry == nullptr)
	{
		return;
	}

	Entry->Settings = Settings;
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Content->Slot))
	{
		if (CanvasSlot->GetAlignment() != Settings.Alignment)
		{
			CanvasSlot->SetAlignment(Settings.Alignment);
		}
	}
}

void UDsWorldMarkerLayer::SnapMarker(UWidget* Content)
{
	if (FDsWorldMarkerEntry* Entry = FindMarker(Content))
	{
		Entry->bPlaced = false;
		Entry->Velocity = FVector2D::ZeroVector;
	}
}

bool UDsWorldMarkerLayer::GetMarkerState(const UWidget* Content, FDsWorldMarkerState& OutState) const
{
	if (const FDsWorldMarkerEntry* Entry = FindMarker(Content))
	{
		OutState = Entry->State;
		return true;
	}
	return false;
}

bool UDsWorldMarkerLayer::ResolveMarker(const FDsWorldMarkerSettings& Settings, const FVector2D& LayerSize,
	const FVector& CameraLocation, const FRotator& CameraRotation, const FVector& WorldLocation,
	bool bProjected, const FVector2D& Projected, FDsWorldMarkerState& OutState)
{
	OutState = FDsWorldMarkerState();

	const FVector To = WorldLocation - CameraLocation;
	OutState.Distance = static_cast<float>(To.Size());

	// Too far to be worth a marker, and how nearly so.
	if (Settings.MaxDistance > 0.0f)
	{
		if (OutState.Distance > Settings.MaxDistance)
		{
			return false;
		}
		if (Settings.FadeDistance > 0.0f)
		{
			OutState.Fade = FMath::Clamp((Settings.MaxDistance - OutState.Distance) / Settings.FadeDistance, 0.0f, 1.0f);
		}
	}

	const FRotationMatrix View(CameraRotation);
	const double Ahead = FVector::DotProduct(To, View.GetScaledAxis(EAxis::X));
	const double Right = FVector::DotProduct(To, View.GetScaledAxis(EAxis::Y));
	const double Up = FVector::DotProduct(To, View.GetScaledAxis(EAxis::Z));

	const FVector2D Centre = LayerSize * 0.5;
	const bool bAhead = Ahead > UE_KINDA_SMALL_NUMBER && bProjected;

	// Where the marker would like to be. Behind the camera a projection is
	// either refused or mirrored through the middle of the screen; what is
	// wanted there is only the side the target is on, thrown far out along it.
	FVector2D Wanted;
	if (bAhead)
	{
		Wanted = Projected + Settings.ScreenOffset;
	}
	else
	{
		FVector2D Side(Right, -Up);
		if (!Side.Normalize())
		{
			// Straight behind: down is as good a way to turn as any, and it is
			// the one a player expects from "it is behind you".
			Side = FVector2D(0.0, 1.0);
		}
		Wanted = Centre + Side * DsWorldMarker::FarAway;
	}

	const double Inset = FMath::Min<double>(Settings.EdgeInset, FMath::Min(Centre.X, Centre.Y));
	const FVector2D Min(Inset, Inset);
	const FVector2D Max(LayerSize.X - Inset, LayerSize.Y - Inset);

	FVector2D Held;
	float Angle = 0.0f;
	const bool bMoved = DsMotion::ClampToRect(Wanted, Min, Max, Held, Angle);

	OutState.Angle = Angle;
	OutState.bClamped = bMoved || !bAhead;

	if (OutState.bClamped && Settings.Edge == EDsMarkerEdge::Hide)
	{
		return false;
	}

	OutState.Position = OutState.bClamped ? Held : Wanted;
	OutState.bOnScreen = true;
	return true;
}

bool UDsWorldMarkerLayer::ProjectToLayer(APlayerController* Player, const FVector& WorldLocation,
	FVector2D& OutLocal) const
{
	FVector2D OnPlayerScreen;
	if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Player, WorldLocation, OnPlayerScreen,
		/*bPlayerViewportRelative*/ true))
	{
		return false;
	}

	// The projection answers in the space of the widget that holds everything
	// on the player's screen. A layer that fills it shares that space; one
	// that does not is brought into its own through both geometries.
	const FGeometry& Mine = GetCachedGeometry();
	const FGeometry Host = UWidgetLayoutLibrary::GetPlayerScreenWidgetGeometry(Player);

	if (Mine.GetLocalSize().IsNearlyZero() || Host.GetLocalSize().IsNearlyZero())
	{
		OutLocal = OnPlayerScreen;
		return true;
	}

	const FVector2f Absolute = Host.LocalToAbsolute(FVector2f(OnPlayerScreen));
	const FVector2f Local = Mine.AbsoluteToLocal(Absolute);
	OutLocal = FVector2D(Local);
	return true;
}

void UDsWorldMarkerLayer::UpdateMarkers(float DeltaTime)
{
	if (Markers.IsEmpty())
	{
		return;
	}

	// A widget destroyed behind the layer's back takes its marker with it.
	Markers.RemoveAll([](const FDsWorldMarkerEntry& Entry) { return Entry.Content == nullptr; });

	APlayerController* Player = GetOwningPlayer();

	FVector CameraLocation = FVector::ZeroVector;
	FRotator CameraRotation = FRotator::ZeroRotator;
	if (Player != nullptr)
	{
		Player->GetPlayerViewPoint(CameraLocation, CameraRotation);
	}

	const FVector2D LayerSize(GetCachedGeometry().GetLocalSize());
	const float Dt = FMath::Clamp(DeltaTime, 0.0f, 0.1f);

	for (FDsWorldMarkerEntry& Entry : Markers)
	{
		UWidget* Content = Entry.Content;

		bool bDraw = false;
		FDsWorldMarkerState State;

		if (Entry.bShown && Player != nullptr && !LayerSize.IsNearlyZero())
		{
			FVector2D Projected = FVector2D::ZeroVector;
			const bool bProjected = ProjectToLayer(Player, Entry.WorldLocation, Projected);
			bDraw = ResolveMarker(Entry.Settings, LayerSize, CameraLocation, CameraRotation,
				Entry.WorldLocation, bProjected, Projected, State);
		}

		if (!bDraw)
		{
			Entry.State = State;
			Entry.State.bOnScreen = false;
			Entry.bPlaced = false;
			Entry.Velocity = FVector2D::ZeroVector;
			if (Content->GetVisibility() != ESlateVisibility::Collapsed)
			{
				Content->SetVisibility(ESlateVisibility::Collapsed);
			}
			continue;
		}

		// Follow, or land: the first step after being hidden, and any step
		// that is really a cut, puts the marker on its target outright.
		FVector2D Position = State.Position;
		if (Entry.bPlaced && Entry.Settings.SmoothTime > 0.0f
			&& FVector2D::Distance(Entry.State.Position, State.Position) < DsWorldMarker::SnapDistance)
		{
			Position = Entry.State.Position;
			DsMotion::SmoothDamp(Position, Entry.Velocity, State.Position, Entry.Settings.SmoothTime, Dt);
		}
		else
		{
			Entry.Velocity = FVector2D::ZeroVector;
		}

		Entry.bPlaced = true;
		State.Position = Position;
		Entry.State = State;

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Content->Slot))
		{
			// Compared before it is written: a marker on something standing
			// still would otherwise invalidate the layer's layout every frame.
			if (!CanvasSlot->GetPosition().Equals(Position, 0.02))
			{
				CanvasSlot->SetPosition(Position);
			}
		}

		if (Content->GetVisibility() == ESlateVisibility::Collapsed
			|| Content->GetVisibility() == ESlateVisibility::Hidden)
		{
			Content->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
}

#if WITH_EDITOR
const FText UDsWorldMarkerLayer::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
