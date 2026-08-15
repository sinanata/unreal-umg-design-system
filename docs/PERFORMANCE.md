# Performance

Almost no UI library publishes numbers. This one does, because a claim you
cannot check is not an engineering claim — and because the only way to notice a
regression in the style cache is to have measured it before.

Everything below is reproducible on your own machine:

```
Ds.Bench            # 500 widgets, the default
Ds.Bench 2000       # any count
```

`Ds.Bench` builds N `DsButton`s across every variant and size, takes each one's
Slate widget, then broadcasts a theme change and times the restyle. It reports
style-cache hits and misses alongside, because the miss count is the number that
actually explains the timings.

## Measured

UE 5.8.1 source build, Development editor target, Windows 11, per-widget figures
in milliseconds.

| Measure | 500 widgets | Per widget |
| --- | ---: | ---: |
| Construction (`ConstructWidget` + `TakeWidget`) | 15.90 ms | 0.0318 ms |
| Restyle (a full theme swap, every widget) | 1.41 ms | 0.0028 ms |
| Style-cache hit rate | 1490 / 1500 | 99.3% |
| **Style objects built for 500 buttons** | **5** | — |

That last row is the point of the whole caching layer. Five distinct
`(theme, variant)` pairs appear across 500 widgets, so five `FButtonStyle`
objects exist — each one eight brushes — and every button holds a shared
reference to one of them. In 0.1.0 the same screen built 500 of them and kept
500 private copies.

A full theme swap across 500 live widgets costs **1.4 ms**, which is well inside
a frame at 60 Hz. That is what makes runtime re-theming a feature rather than a
loading screen.

## Why it is fast

Four decisions, in the order they matter:

**Styles are shared, not copied** (`FDsStyleCache`). Keyed by theme, revision,
and variant; entries drop when the theme revision moves. The shared reference
doubles as the stable storage Slate requires — setters like
`SButton::SetButtonStyle` retain the raw pointer, and a `TSharedRef` held by
both the cache and the widget outlives any frame.

**The theme resolves once per revision, not once per widget.**
`FDsThemeBinding` caches the resolved theme against a global counter, so a
`SynchronizeProperties` that changes nothing costs an integer comparison instead
of a walk through `GEngine → World → GameInstance → Subsystem`.

**The font resolves once per theme change.** `MakeFontInfo` used to call
`FontFamily.LoadSynchronous()` on every call — once per text widget per restyle.

**Restyles coalesce.** Editing a token fires `RequestBroadcast`, which collapses
to one restyle at the end of the frame. Dragging a colour picker writes a
property per tick; without this, every widget on screen rebuilt its styles at
that rate.

## Animation costs nothing at rest

Every animation in the system — the button's press scale, the toggle knob, the
skeleton pulse — registers a Slate **active timer** while it runs and
unregisters when it settles. There are no `Tick` functions, no volatile widgets,
and no per-frame work when nothing is moving.

Reduced motion goes further: `GetMotionFast()` returns zero, and the widgets
skip registering the timer at all rather than running a zero-length
interpolation.

## What the system does not do for you

Being honest about the boundary matters more than the numbers above:

- **Widget count is still yours.** A design system cannot make 4,000 widgets
  cheap. Use `DsListView` / `DsTileView` for anything long: virtualization means
  a 10,000-item inventory builds a couple of dozen row widgets.
- **Layout still costs what layout costs.** Epic's own
  [UMG optimization guidance](https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-umg-in-unreal-engine)
  applies unchanged: prefer `DsStack` and overlays to canvas panels, which
  increment the layer ID per child and cost a draw call each; prefer `DsSpacer`
  to a sized box around nothing.
- **Bound attributes still poll.** Nothing here binds an attribute per frame,
  and neither should your screens — drive Ds widgets from events
  (`OnHealthChanged`), not from a binding that re-reads every frame.

## Profiling a real screen

`Ds.Bench` measures this system in isolation. For a screen in your game:

- **Slate Insights** (Unreal Insights → enable the Slate Insights plugin) shows
  per-frame paints, invalidations, and layout passes, and which widget caused
  each one.
- **Widget Reflector** (`Tools → Debug → Widget Reflector`) is the fastest way
  to find a widget that repaints when it should not.
- `Ds.Bench` prints live cache entries; a hit rate well below 99% on a real
  screen means widgets are asking for many distinct variants, which is worth
  understanding before it is worth optimizing.
