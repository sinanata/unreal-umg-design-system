// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsInputDevice.h"

#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"

namespace
{
	EDsInputDevice GCurrentDevice = EDsInputDevice::KeyboardMouse;
	TOptional<EDsInputDevice> GDeviceOverride;
	FSimpleMulticastDelegate GOnDeviceChanged;

	void SetDevice(EDsInputDevice NewDevice)
	{
		if (GCurrentDevice != NewDevice)
		{
			GCurrentDevice = NewDevice;
			GOnDeviceChanged.Broadcast();
		}
	}

	/**
	 * Classifies raw input into a device. A pre-processor sees events before
	 * any widget does, so this works regardless of which widget has focus - and
	 * regardless of whether the event ends up being handled at all.
	 *
	 * Every handler returns false: this observes, it never consumes.
	 */
	class FDsInputDeviceProcessor : public IInputProcessor
	{
	public:
		virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			SetDevice(Event.GetKey().IsGamepadKey()
				? EDsInputDevice::Gamepad
				: EDsInputDevice::KeyboardMouse);
			return false;
		}

		virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Event) override
		{
			// Sticks rest slightly off centre on worn hardware, so a deadzone
			// keeps a controller sitting on a desk from stealing the prompts.
			if (FMath::Abs(Event.GetAnalogValue()) > 0.25f && Event.GetKey().IsGamepadKey())
			{
				SetDevice(EDsInputDevice::Gamepad);
			}
			return false;
		}

		virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			SetDevice(Event.IsTouchEvent() ? EDsInputDevice::Touch : EDsInputDevice::KeyboardMouse);
			return false;
		}

		virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			SetDevice(Event.IsTouchEvent() ? EDsInputDevice::Touch : EDsInputDevice::KeyboardMouse);
			return false;
		}

		virtual const TCHAR* GetDebugName() const override { return TEXT("DsInputDevice"); }
	};

	TSharedPtr<FDsInputDeviceProcessor> GProcessor;
}

EDsInputDevice FDsInputDevice::GetCurrent()
{
	return GDeviceOverride.IsSet() ? GDeviceOverride.GetValue() : GCurrentDevice;
}

FSimpleMulticastDelegate& FDsInputDevice::OnDeviceChanged()
{
	return GOnDeviceChanged;
}

void FDsInputDevice::SetDeviceOverride(TOptional<EDsInputDevice> Override)
{
	const EDsInputDevice Before = GetCurrent();
	GDeviceOverride = Override;
	if (GetCurrent() != Before)
	{
		GOnDeviceChanged.Broadcast();
	}
}

void FDsInputDevice::Register()
{
	// A dedicated server has no Slate application; everything here no-ops there
	// rather than needing a guard at every call site.
	if (!FSlateApplication::IsInitialized() || GProcessor.IsValid())
	{
		return;
	}

	GProcessor = MakeShared<FDsInputDeviceProcessor>();
	FSlateApplication::Get().RegisterInputPreProcessor(GProcessor);
}

void FDsInputDevice::Unregister()
{
	if (GProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(GProcessor);
	}
	GProcessor.Reset();
	GOnDeviceChanged.Clear();
}
