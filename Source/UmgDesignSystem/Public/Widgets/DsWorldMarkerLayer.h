// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/CanvasPanel.h"
#include "DsTypes.h"
#include "DsWorldMarkerLayer.generated.h"

class APlayerController;
class FActiveTimerHandle;
class UCanvasPanelSlot;

/** How one marker follows its place in the world. */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsWorldMarkerSettings
{
	GENERATED_BODY()

	/** Added to the projected point, in Slate units: (0, -24) sits the marker above its target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FVector2D ScreenOffset = FVector2D::ZeroVector;

	/** Which point of the marker lies on the target: (0.5, 0.5) its middle, (0.5, 1) the middle of its bottom edge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FVector2D Alignment = FVector2D(0.5, 0.5);

	/**
	 * Roughly how long the marker takes to catch a target that has moved, in
	 * seconds. A projection is exact and a projection of something that moves
	 * is exactly noisy; a short follow takes the noise out without the marker
	 * seeming to float. Zero follows the projection as it is.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ClampMin = "0"))
	float SmoothTime = 0.08f;

	/** What happens when the target is off the screen or behind the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	EDsMarkerEdge Edge = EDsMarkerEdge::Hide;

	/** How far inside the screen's edges a marker is kept, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ClampMin = "0"))
	float EdgeInset = 48.0f;

	/** Past this distance from the camera the marker is not shown. Zero for no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ClampMin = "0"))
	float MaxDistance = 0.0f;

	/** The last stretch before MaxDistance, over which FDsWorldMarkerState::Fade runs from one to nought. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System", meta = (ClampMin = "0"))
	float FadeDistance = 0.0f;
};

/** Where a marker is this frame, for whoever drew it to dress it accordingly. */
USTRUCT(BlueprintType)
struct UMGDESIGNSYSTEM_API FDsWorldMarkerState
{
	GENERATED_BODY()

	/** On screen now: its target is in view, or it is held at the edge. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	bool bOnScreen = false;

	/** Held at the screen's edge because its target is outside it. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	bool bClamped = false;

	/** Where the target lies from the screen's middle, degrees clockwise from straight up. What an arrow turns to. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	float Angle = 0.0f;

	/** From the camera to the target, in world units. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	float Distance = 0.0f;

	/** One near, nought at MaxDistance. The layer does not fade the marker itself; its owner may. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	float Fade = 1.0f;

	/** Where the marker is, in the layer's own space. */
	UPROPERTY(BlueprintReadOnly, Category = "Design System")
	FVector2D Position = FVector2D::ZeroVector;
};

/** One marker as the layer keeps it. */
USTRUCT()
struct FDsWorldMarkerEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UWidget> Content;

	UPROPERTY()
	FDsWorldMarkerSettings Settings;

	UPROPERTY()
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY()
	FDsWorldMarkerState State;

	/** Asked to be shown. Whether it is drawn also depends on where its target is. */
	bool bShown = false;

	/** The follow's own velocity, and whether there is a position to follow from. */
	FVector2D Velocity = FVector2D::ZeroVector;
	bool bPlaced = false;
};

/**
 * A layer of widgets that stay on things in the world.
 *
 * A prompt over a door handle, a name over a head, an arrow to an objective:
 * each is an ordinary widget, added here as a marker and told where in the
 * world it belongs. Every frame the layer projects that place through the
 * owning player's camera and moves the widget to it - smoothly, because a
 * marker nailed to a projection shakes with every wobble of what it is on.
 *
 * A marker whose target leaves the screen either goes (Hide) or is held at the
 * edge on the side its target is (Clamp), with the bearing reported so it can
 * show an arrow. That one switch is the difference between a prompt, which is
 * only worth showing on the thing itself, and a guide, which is most useful
 * precisely when the thing is behind you.
 *
 * Fill the player's screen with it. It draws nothing of its own and takes no
 * input; markers keep their own hit-testing.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsWorldMarkerLayer : public UCanvasPanel
{
	GENERATED_BODY()

public:
	/**
	 * Puts a widget on the layer as a marker. It starts hidden: give it a
	 * place with SetMarkerLocation and show it with SetMarkerShown. Adding the
	 * same widget again only replaces its settings.
	 */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void AddMarker(UWidget* Content, const FDsWorldMarkerSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void RemoveMarker(UWidget* Content);

	/** Where in the world the marker belongs. Cheap; call it every frame for something that moves. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMarkerLocation(UWidget* Content, FVector WorldLocation);

	/** Asks for the marker to be drawn, or not. A marker shown again arrives at its target rather than gliding to it. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMarkerShown(UWidget* Content, bool bShown);

	/** Replaces a marker's settings without disturbing where it is. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMarkerSettings(UWidget* Content, const FDsWorldMarkerSettings& Settings);

	/** The marker's next step lands on its target instead of easing to it: after a cut, a teleport, a new target. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SnapMarker(UWidget* Content);

	/** Where the marker is this frame. False for a widget that is not a marker here. */
	UFUNCTION(BlueprintPure, Category = "Design System")
	bool GetMarkerState(const UWidget* Content, FDsWorldMarkerState& OutState) const;

	UFUNCTION(BlueprintPure, Category = "Design System")
	int32 GetMarkerCount() const { return Markers.Num(); }

	/**
	 * One step for every marker. The layer calls this itself each frame while
	 * it is on screen; it is public for a test, and for a screen that wants to
	 * step its markers at a moment of its own choosing.
	 */
	void UpdateMarkers(float DeltaTime);

	/**
	 * Where a point in the world falls on a layer of a given size, and what
	 * that means for a marker with these settings. The whole of the layer's
	 * judgement in one pure function, given the camera and a projection that
	 * has already been made - which is what lets it be tested without a world.
	 *
	 * bProjected and Projected are what the engine's projection answered, in
	 * the layer's space. Returns false when the marker should not be drawn.
	 */
	static bool ResolveMarker(const FDsWorldMarkerSettings& Settings, const FVector2D& LayerSize,
		const FVector& CameraLocation, const FRotator& CameraRotation, const FVector& WorldLocation,
		bool bProjected, const FVector2D& Projected, FDsWorldMarkerState& OutState);

	// UWidget interface
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FDsWorldMarkerEntry* FindMarker(const UWidget* Content);
	const FDsWorldMarkerEntry* FindMarker(const UWidget* Content) const;

	EActiveTimerReturnType HandleActiveTimer(double InCurrentTime, float InDeltaTime);

	/** Projects a world point into this layer's own space through the owning player's camera. */
	bool ProjectToLayer(APlayerController* Player, const FVector& WorldLocation, FVector2D& OutLocal) const;

	UPROPERTY(Transient)
	TArray<FDsWorldMarkerEntry> Markers;

	TSharedPtr<FActiveTimerHandle> TickHandle;
};
