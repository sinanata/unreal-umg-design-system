// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsMotion.h"

namespace DsMotion
{
	void FillRect(EDsFillDirection Direction, float Size, float From, float To,
		float GlyphStart, float GlyphEnd, FVector2f& OutOffset, FVector2f& OutSize)
	{
		const float Lo = FMath::Clamp(FMath::Min(From, To), 0.0f, 1.0f);
		const float Hi = FMath::Clamp(FMath::Max(From, To), 0.0f, 1.0f);

		// The artwork's own run along the axis. A fill of nought is its start,
		// a fill of one its end - and the last sliver past either goes with the
		// nearest end, so a full glyph is whole and an empty one shows nothing.
		const float Start = FMath::Clamp(GlyphStart, 0.0f, 1.0f);
		const float End = FMath::Clamp(FMath::Max(GlyphEnd, Start), 0.0f, 1.0f);

		const auto Along = [Start, End](float Fraction)
		{
			if (Fraction <= 0.0f)
			{
				return 0.0f;
			}
			if (Fraction >= 1.0f)
			{
				return 1.0f;
			}
			return FMath::Lerp(Start, End, Fraction);
		};

		const float A = Along(Lo) * Size;
		const float B = Along(Hi) * Size;
		const float Length = FMath::Max(0.0f, B - A);

		switch (Direction)
		{
		case EDsFillDirection::TopToBottom:
			OutOffset = FVector2f(0.0f, A);
			OutSize = FVector2f(Size, Length);
			break;
		case EDsFillDirection::LeftToRight:
			OutOffset = FVector2f(A, 0.0f);
			OutSize = FVector2f(Length, Size);
			break;
		case EDsFillDirection::RightToLeft:
			OutOffset = FVector2f(Size - B, 0.0f);
			OutSize = FVector2f(Length, Size);
			break;
		case EDsFillDirection::BottomToTop:
		default:
			OutOffset = FVector2f(0.0f, Size - B);
			OutSize = FVector2f(Size, Length);
			break;
		}
	}

	/**
	 * The decay of a critically damped spring over one step, as a rational
	 * that never overshoots. A named function rather than one in an anonymous
	 * namespace: unity builds merge translation units, and anonymous symbols
	 * of the same name collide the day two of them land in one blob.
	 */
	static double SpringDecay(double Omega, double DeltaTime)
	{
		const double X = Omega * DeltaTime;
		return 1.0 / (1.0 + X + 0.48 * X * X + 0.235 * X * X * X);
	}

	void SmoothDamp(FVector2D& Position, FVector2D& Velocity, const FVector2D& Target,
		float SmoothTime, float DeltaTime)
	{
		if (SmoothTime <= KINDA_SMALL_NUMBER || DeltaTime <= 0.0f)
		{
			if (SmoothTime <= KINDA_SMALL_NUMBER)
			{
				Position = Target;
				Velocity = FVector2D::ZeroVector;
			}
			return;
		}

		const double Omega = 2.0 / SmoothTime;
		const double Exp = SpringDecay(Omega, DeltaTime);

		const FVector2D Change = Position - Target;
		const FVector2D Temp = (Velocity + Change * Omega) * DeltaTime;

		Velocity = (Velocity - Temp * Omega) * Exp;
		Position = Target + (Change + Temp) * Exp;
	}

	void SmoothDamp(float& Value, float& Velocity, float Target, float SmoothTime, float DeltaTime)
	{
		if (SmoothTime <= KINDA_SMALL_NUMBER || DeltaTime <= 0.0f)
		{
			if (SmoothTime <= KINDA_SMALL_NUMBER)
			{
				Value = Target;
				Velocity = 0.0f;
			}
			return;
		}

		const double Omega = 2.0 / SmoothTime;
		const double Exp = SpringDecay(Omega, DeltaTime);

		const double Change = Value - Target;
		const double Temp = (Velocity + Change * Omega) * DeltaTime;

		Velocity = static_cast<float>((Velocity - Temp * Omega) * Exp);
		Value = static_cast<float>(Target + (Change + Temp) * Exp);
	}

	bool ClampToRect(const FVector2D& Point, const FVector2D& RectMin, const FVector2D& RectMax,
		FVector2D& OutPoint, float& OutAngle)
	{
		const FVector2D Centre = (RectMin + RectMax) * 0.5;
		const FVector2D Half = (RectMax - RectMin) * 0.5;
		const FVector2D Away = Point - Centre;

		// Clockwise from straight up, with y running down the screen.
		OutAngle = Away.IsNearlyZero()
			? 0.0f
			: static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Away.X, -Away.Y)));

		if (Half.X <= 0.0 || Half.Y <= 0.0)
		{
			OutPoint = Centre;
			return !Away.IsNearlyZero();
		}

		// How far along the line from the centre the rectangle's edge is: the
		// nearer of the two walls the line is heading for.
		const double ScaleX = FMath::Abs(Away.X) > UE_DOUBLE_SMALL_NUMBER ? Half.X / FMath::Abs(Away.X) : TNumericLimits<double>::Max();
		const double ScaleY = FMath::Abs(Away.Y) > UE_DOUBLE_SMALL_NUMBER ? Half.Y / FMath::Abs(Away.Y) : TNumericLimits<double>::Max();
		const double Scale = FMath::Min(ScaleX, ScaleY);

		if (Scale >= 1.0)
		{
			OutPoint = Point;
			return false;
		}

		OutPoint = Centre + Away * Scale;
		return true;
	}

	FPose Evaluate(EDsIconMotion Motion, float Clock)
	{
		FPose Pose;

		switch (Motion)
		{
		case EDsIconMotion::Pulse:
		{
			// A heartbeat rather than a sine: two quick swells and a rest, which
			// is what makes it read as alive instead of as breathing.
			const float Beat = FMath::Frac(Clock * 1.15f);
			const float First = FMath::Max(0.0f, 1.0f - FMath::Abs(Beat - 0.10f) / 0.10f);
			const float Second = FMath::Max(0.0f, 1.0f - FMath::Abs(Beat - 0.34f) / 0.12f);
			Pose.Scale = 1.0f + 0.16f * First + 0.10f * Second;
			break;
		}
		case EDsIconMotion::Blink:
			Pose.Alpha = 0.35f + 0.65f * (0.5f + 0.5f * FMath::Cos(Clock * UE_TWO_PI * 1.4f));
			break;
		case EDsIconMotion::Spin:
			Pose.Angle = FMath::Fmod(Clock * UE_TWO_PI * 0.9f, UE_TWO_PI);
			break;
		case EDsIconMotion::Swing:
			Pose.Angle = FMath::DegreesToRadians(16.0f) * FMath::Sin(Clock * UE_TWO_PI * 2.2f);
			Pose.Pivot = FVector2f(0.5f, 0.12f);
			break;
		case EDsIconMotion::Bob:
			Pose.Offset = FVector2f(0.0f, -0.10f * (0.5f + 0.5f * FMath::Sin(Clock * UE_TWO_PI * 1.1f)));
			break;
		case EDsIconMotion::Shake:
			Pose.Offset = FVector2f(0.07f * FMath::Sin(Clock * UE_TWO_PI * 9.0f), 0.0f);
			break;
		case EDsIconMotion::None:
		default:
			break;
		}

		return Pose;
	}
}
