// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTypes.h"

/**
 * The arithmetic behind the meters and the markers, kept apart from the
 * widgets that draw with it.
 *
 * Everything here is a pure function of its arguments: no theme, no Slate, no
 * world. That is what lets the automation tests state what "the heart is half
 * full" and "the marker has settled" mean as numbers, instead of as a
 * screenshot somebody has to look at.
 */
namespace DsMotion
{
	/**
	 * The part of a square glyph that lies between two fill fractions.
	 *
	 * `From` and `To` are fractions of the fill, 0 empty to 1 full. `GlyphStart`
	 * and `GlyphEnd` say where along the fill axis the artwork itself begins
	 * and ends, as fractions of the box - an icon drawn on a 24-unit grid rarely
	 * touches its edges, and a heart whose paint runs from 20% to 88% of its box
	 * would otherwise read a third full at "half".
	 *
	 * OutOffset and OutSize are in the same units as Size, relative to the
	 * glyph's own top-left corner.
	 */
	UMGDESIGNSYSTEM_API void FillRect(EDsFillDirection Direction, float Size, float From, float To,
		float GlyphStart, float GlyphEnd, FVector2f& OutOffset, FVector2f& OutSize);

	/**
	 * One step of a critically damped follow: `Position` moves toward `Target`
	 * and arrives without overshooting, whatever the frame length.
	 *
	 * `SmoothTime` is roughly how long it takes to cover most of the distance.
	 * Zero or less snaps.
	 */
	UMGDESIGNSYSTEM_API void SmoothDamp(FVector2D& Position, FVector2D& Velocity, const FVector2D& Target,
		float SmoothTime, float DeltaTime);

	/** The same, for one number. */
	UMGDESIGNSYSTEM_API void SmoothDamp(float& Value, float& Velocity, float Target, float SmoothTime,
		float DeltaTime);

	/**
	 * Holds a point inside a rectangle by sliding it along the line from the
	 * rectangle's centre.
	 *
	 * Returns true when the point had to be moved. OutAngle is the bearing of
	 * the original point from the centre, in degrees clockwise from straight
	 * up - what an arrow at the edge should be turned to.
	 */
	UMGDESIGNSYSTEM_API bool ClampToRect(const FVector2D& Point, const FVector2D& RectMin,
		const FVector2D& RectMax, FVector2D& OutPoint, float& OutAngle);

	/** A point on a circle, degrees clockwise from twelve o'clock, y down. */
	inline FVector2f OnCircle(const FVector2f& Centre, float Radius, float Degrees)
	{
		const float Radians = FMath::DegreesToRadians(Degrees - 90.0f);
		return Centre + FVector2f(FMath::Cos(Radians), FMath::Sin(Radians)) * Radius;
	}

	/**
	 * What a looping motion does to a glyph at a moment in time.
	 *
	 * Scale multiplies the glyph about its middle, Angle turns it (radians),
	 * Offset moves it (as a fraction of its size) and Alpha fades it. A motion
	 * of None, or a Clock that is not running, is the identity.
	 */
	struct FPose
	{
		float Scale = 1.0f;
		float Angle = 0.0f;
		FVector2f Offset = FVector2f::ZeroVector;
		float Alpha = 1.0f;
		/** Where the glyph turns about, as a fraction of its box. */
		FVector2f Pivot = FVector2f(0.5f, 0.5f);
	};

	UMGDESIGNSYSTEM_API FPose Evaluate(EDsIconMotion Motion, float Clock);
}
