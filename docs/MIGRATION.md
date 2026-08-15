# Migrating from 0.1.0 to 0.1.1

0.1.1 spends the project's API-break budget in one go, on purpose: the token layer
settles after this, so everything structural had to land first.

Most projects will not notice. If you drop `Ds` widgets in the designer and swap
themes through the subsystem, nothing you wrote has changed. The breaks are in
the style layer, which only custom widgets and hand-styled stock widgets touch.

## The short version

| If you… | Then… |
| --- | --- |
| Use Ds widgets in the designer | Nothing to do. |
| Swap themes with `UDsThemeSubsystem` | Nothing to do. |
| Call `FDsStyles::` builders from C++ | Geometry functions now take the theme. See below. |
| Broadcast `FDsThemeEvents::OnThemeChanged` yourself | Call `FDsThemeEvents::Broadcast()` instead. |
| Subclass a Ds widget | The theme subscription moved into `FDsThemeBinding`. |
| Have a `UDsTheme` asset | It loads and works. Re-save it to pick up the new tokens. |

## Geometry functions take the theme

Control heights, icon sizes, and input heights were literals inside `FDsStyles`.
They are tokens now (`UDsTheme::Metrics`) and scale with the theme's density, so
the functions that report them need to know which theme you mean.

```cpp
// 0.1.0
const float Height = FDsStyles::GetButtonHeight(EDsControlSize::Large);
const float Icon   = FDsStyles::GetIconSize(EDsIconSize::MD);
const float Field  = FDsStyles::GetTextBoxHeight();

// 0.1.1
const UDsTheme& Theme = *UDsTheme::Resolve(this);
const float Height = Theme.GetControlHeight(EDsControlSize::Large);
const float Icon   = Theme.GetIconSize(EDsIconSize::MD);
const float Field  = FDsStyles::GetTextBoxHeight(Theme);
```

`FDsStyles::GetButtonHeight(Theme, Size)` and
`FDsStyles::GetIconSize(Theme, Size)` still exist and forward to the theme; the
theme accessors are the shorter road.

## Spacing scales with density

`Theme.Space4` is still the authored value. `Theme.GetSpace(EDsSpace::S4)` is
that value scaled by density and the UI multiplier, and it is what widgets
should use. Reading the field directly now means "ignore density", which is
occasionally what you want and usually not.

## Signal through `Broadcast`, not the delegate

```cpp
FDsThemeEvents::OnThemeChanged.Broadcast();   // 0.1.0 — no longer correct
FDsThemeEvents::Broadcast();                  // 0.1.1 — immediate
FDsThemeEvents::RequestBroadcast();           // 0.1.1 — coalesced to end of frame
```

The delegate is still where you *subscribe*. Broadcasting through it skips the
revision counter, which leaves every cached style stale and every widget's
early-out wrong. `Tools/lint_ds.py` fails a build for it.

## Custom widgets: the binding replaced the handle

```cpp
// 0.1.0
FDelegateHandle ThemeChangedHandle;
// RebuildWidget
if (!ThemeChangedHandle.IsValid())
{
    ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UMyWidget::HandleThemeChanged);
}
// ApplyDsStyle
const UDsTheme& Theme = *UDsTheme::Resolve(this);
// ReleaseSlateResources
if (ThemeChangedHandle.IsValid())
{
    FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
    ThemeChangedHandle.Reset();
}

// 0.1.1
FDsThemeBinding ThemeBinding;
// RebuildWidget
ThemeBinding.Bind(this, &UMyWidget::HandleThemeChanged);
// ApplyDsStyle
const UDsTheme& Theme = ThemeBinding.Resolve(this);
// ReleaseSlateResources
ThemeBinding.Unbind();
```

`Bind` and `Unbind` are idempotent, and `Resolve` caches against the theme
revision — so the migration is also the performance fix.

## Styles come from the cache

Building a style per widget still works, but `FDsStyleCache` hands out a shared
one and satisfies Slate's stable-pointer requirement at the same time:

```cpp
// 0.1.1
TSharedPtr<const FButtonStyle> ButtonStyle;   // member
ButtonStyle = FDsStyleCache::GetButtonStyle(Theme, TEXT("primary"));
MyButton->SetButtonStyle(ButtonStyle.Get());
// Release after the Slate widgets, which hold the raw pointer into it.
```

## `UDsTheme` is a `UPrimaryDataAsset`

Existing assets load unchanged — `UPrimaryDataAsset` derives from `UDataAsset`.
The gain is that the Asset Manager can now cook a theme referenced only from
project settings, which used to need a `PrimaryAssetLabel` or a
`DirectoriesToAlwaysCook` entry. If you added one of those as a workaround, you
can drop it.

## `BarHeight` defaults to zero

`UDsProgressBar::BarHeight` was `8.0f`; it is now `0.0f`, meaning "take the
theme metric". An existing widget with an explicit value keeps it. A widget
still on the old default now follows the theme, which is the intent.

`UDsDivider::Thickness` changed the same way: zero means the theme's hairline.

## New things worth knowing about

- **Density**: `Theme.Density` and `bEnforceMinTouchTarget` scale the whole
  system. See [THEMING.md](THEMING.md).
- **Inheritance**: set `Parent` on a theme and override only what differs.
- **Focus**: every focusable widget now draws a ring from `Theme.FocusRing`.
  If you built a custom focus visual, you can drop it.
- **Accessibility**: widgets label themselves; `AccessibleLabel` is where you
  override, and icon-only buttons are the one place you should.
- **Overlays**: `UDsOverlaySubsystem::ShowToast` / `ShowConfirm` replace
  hand-built dialogs and notification stacks.
