# Security policy

## Supported versions

| Version | Supported |
| --- | --- |
| 0.1.x (UE 5.8) | Yes |
| Older | No, upgrade to 0.1.1 |

The plugin tracks one engine version at a time. `main` targets **Unreal Engine 5.8**; when the
base moves, a `release/5.8` branch is cut and receives security fixes only.

## Scope

This is a UI plugin: it draws widgets, reads SVG files from disk, and serializes theme assets. The
realistic vulnerability classes are:

- **Memory safety in Slate paint or style handling** — dangling style pointers, out-of-bounds
  brush or geometry math, use-after-free on widget teardown. These can be reachable from
  user-supplied theme data, so treat them as security issues, not just crashes.
- **Path handling in the icon loader** — `UDsSettings::AdditionalIconDirectories` and
  `UDsIconLibrary::ResolveIconPath` build filesystem paths. Traversal outside the project or
  plugin directory would be a bug worth reporting privately.
- **Token import** — `Ds.Tokens.Import` parses untrusted JSON. Parser crashes or unbounded
  allocation belong here.

Rendering something ugly, a wrong color, or a layout bug is a normal issue, not a security report.

## Reporting

Use GitHub's private vulnerability reporting on this repository
(**Security → Report a vulnerability**), or email the address on
[github.com/sinanata](https://github.com/sinanata). Please include the engine version, the plugin
version or commit, and a reproduction — a theme asset, an SVG, or a token JSON file is usually
enough.

Expect an acknowledgement within a week. This is a single-maintainer project, so please allow
reasonable time before public disclosure; there is no bounty, but you will be credited in the
changelog unless you would rather not be.
