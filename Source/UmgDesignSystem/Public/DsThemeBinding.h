// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "DsTheme.h"

/**
 * The theme half of the widget lifecycle contract, in one member.
 *
 * Every Ds widget embeds one of these instead of hand-rolling a
 * FDelegateHandle: it owns the subscription, and it caches the resolved theme
 * against FDsThemeEvents' revision counter so a restyle does not walk
 * GEngine -> World -> GameInstance -> Subsystem once per widget per call.
 *
 * Usage, in full:
 *
 *   TSharedRef<SWidget> UMyWidget::RebuildWidget()
 *   {
 *       ...
 *       ThemeBinding.Bind(this, &UMyWidget::HandleThemeChanged);
 *       ApplyDsStyle();
 *       return MySlate.ToSharedRef();
 *   }
 *
 *   void UMyWidget::ApplyDsStyle()
 *   {
 *       if (!MySlate.IsValid()) { return; }
 *       const UDsTheme& Theme = ThemeBinding.Resolve(this);
 *       ...
 *   }
 *
 *   void UMyWidget::HandleThemeChanged()
 *   {
 *       if (GetCachedWidget().IsValid()) { ApplyDsStyle(); }
 *   }
 *
 *   void UMyWidget::ReleaseSlateResources(bool b)
 *   {
 *       Super::ReleaseSlateResources(b);
 *       MySlate.Reset();
 *       ThemeBinding.Unbind();
 *   }
 *
 * Not a USTRUCT on purpose: it holds a delegate handle and a weak pointer,
 * neither of which wants to be serialized or exposed to Blueprint.
 */
struct UMGDESIGNSYSTEM_API FDsThemeBinding
{
	FDsThemeBinding() = default;
	~FDsThemeBinding() { Unbind(); }

	FDsThemeBinding(const FDsThemeBinding&) = delete;
	FDsThemeBinding& operator=(const FDsThemeBinding&) = delete;

	/** Subscribe to theme changes. Idempotent - safe to call on every rebuild. */
	template <typename UserClass>
	void Bind(UserClass* Owner, void (UserClass::*Func)())
	{
		if (!Handle.IsValid() && Owner)
		{
			Handle = FDsThemeEvents::OnThemeChanged.AddUObject(Owner, Func);
		}
	}

	/** Unsubscribe. Call from ReleaseSlateResources. Idempotent. */
	void Unbind()
	{
		if (Handle.IsValid())
		{
			FDsThemeEvents::OnThemeChanged.Remove(Handle);
			Handle.Reset();
		}
	}

	bool IsBound() const { return Handle.IsValid(); }

	/**
	 * The active theme for this widget. Never null. Re-resolves only when the
	 * global revision has moved, so repeated SynchronizeProperties calls cost
	 * an integer comparison rather than a world lookup.
	 */
	const UDsTheme& Resolve(const UObject* Context)
	{
		const uint32 Revision = FDsThemeEvents::GetRevision();
		if (Revision != CachedRevision || !Cached.IsValid())
		{
			Cached = UDsTheme::Resolve(Context);
			CachedRevision = Revision;
		}
		return *Cached.Get();
	}

	/** Forget the cached theme, forcing the next Resolve to walk the chain. */
	void Invalidate()
	{
		Cached.Reset();
		CachedRevision = 0;
	}

private:
	FDelegateHandle Handle;
	TWeakObjectPtr<const UDsTheme> Cached;
	uint32 CachedRevision = 0;
};
