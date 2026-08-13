# Contributing

Issues and PRs welcome. The whole system is a single runtime module — readable in an afternoon.

## Ground rules

- **Tokens, not hex.** Any new visual decision goes through `UDsTheme` + `FDsStyles`. If a widget needs a literal, that literal probably wants to be a token.
- **Stay asset-free.** No `.uasset` in this repo. Palettes are hex in `UDsTheme::ApplyPreset`, styles are builders, the showcase is code.
- **Established values are a deliberate set.** The dark palette, type ramp, component geometry, and icon names form one coherent language; if you change an existing value, say so (and why) in the PR.
- **Follow the widget lifecycle contract** (see `AGENTS.md` / `docs/ARCHITECTURE.md`): subscribe in `RebuildWidget`, style in `ApplyDsStyle`, unsubscribe in `ReleaseSlateResources`, styles in stable members, palette category "Design System".
- **Icons are white-fill SVGs**, snake_case names, added under `Resources/Icons/` — one file is the whole contribution.

## Building and testing

Clone into any UE 5.8 C++ project's `Plugins/` folder and build the editor target. Then run the smoke test:

```
UnrealEditor-Cmd <project>.uproject -game -windowed -resx=1600 -resy=1000 ^
  -nosplash -unattended -nopause -ExecCmds="Ds.Gallery shotquit"
```

Exit 0 + a gallery screenshot in `Saved/Screenshots/` = construction, theming, icons, and paint all work. Run it again with `Ds.Gallery shotquit light` to exercise the runtime re-theme path. Include both screenshots in UI-affecting PRs.

## PR checklist

- [ ] Compiles clean (no new warnings) against UE 5.8.
- [ ] Both smoke tests pass; screenshots attached for visual changes.
- [ ] New tokens/widgets documented in `docs/` and, if API-facing, in `AGENTS.md` + `llms.txt`.
- [ ] `CHANGELOG.md` entry under Unreleased.
- [ ] No content assets, no engine-version-gated API without a guard, no references to any specific host project.
