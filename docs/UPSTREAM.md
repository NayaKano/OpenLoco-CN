# Upstream

OpenLoco-CN 26.12.1 is based on [OpenLoco 9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b), following [v26.12](https://github.com/OpenLoco/OpenLoco/releases/tag/v26.12). The earlier Chinese fork used [0434ea1](https://github.com/OpenLoco/OpenLoco/commit/0434ea15b125649a7b3c0927b901f09bbcf7c578).

## Patches

Use `git format-patch -1 <commit>` to export a change. Review input changes in the order shown. Some share code with the Chinese text implementation in `471767d`.

| Commit | Change |
| --- | --- |
| `e478114` | Bound string writes and measure inline images correctly. |
| `54a1b71` | Allow rebinding map controls. Suspend panning during text entry, shortcut capture and modal dialogs. |
| `8bb76e3` | Keep the original SDL modifiers on queued key presses. |
| `144d854` | Validate object names and omit the empty object sentinel from YAML. The test list depends on `e478114`. |
| `adbe5bf` | Handle short pan taps between keyboard polls without repeating held keys. |
| `1886399` | Read SDL folder selections as UTF-8 and wait for the callback to finish. |

## Chinese text

`471767d` and `6716085` add system font rendering, IME support and localisation. The Windows build uses GDI for missing glyphs. Additional BMP characters take three bytes in the game's fixed-size fields. Custom objects keep their original strings.

Related discussions cover [Chinese translations](https://github.com/OpenLoco/OpenLoco/pull/979), [missing glyphs](https://github.com/OpenLoco/OpenLoco/issues/2041), [game assets](https://github.com/OpenLoco/OpenLoco/issues/4140) and [Korean text rendering](https://github.com/OpenLoco/OpenLoco/pull/3964). Camera rotation uses [upstream’s two existing actions](https://github.com/OpenLoco/OpenLoco/pull/4057).
