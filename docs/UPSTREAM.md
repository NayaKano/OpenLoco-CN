# 上游来源与独立复审说明

最早的个人分支来自上游快照 [0434ea1](https://github.com/OpenLoco/OpenLoco/commit/0434ea15b125649a7b3c0927b901f09bbcf7c578)。本次从 [v26.12](https://github.com/OpenLoco/OpenLoco/releases/tag/v26.12) 之后第 17 个提交 [9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b) 重新导入，再适配中文增强。导入保留上游 MIT 许可和贡献者名单，省去原仓库的自动化目录和三个 SVG 的本地导出路径。旧分支的提交历史没有随此仓库公开。

- [#979](https://github.com/OpenLoco/OpenLoco/pull/979) 提供早期简中翻译背景。[#2041](https://github.com/OpenLoco/OpenLoco/issues/2041) 说明单有语言表时仍可能显示问号。此处将额外字符经过本机系统字体绘制，与原有字符及对象图像分开管理。
- [#4140](https://github.com/OpenLoco/OpenLoco/issues/4140) 讨论中文游戏资源。此分支使用文本覆盖表和系统字体，无需分发原版数据或额外字体文件。
- [#3964](https://github.com/OpenLoco/OpenLoco/pull/3964) 讨论韩文系统字形。此处主要验证 Windows 简体中文，未合入该提案。
- [#4057](https://github.com/OpenLoco/OpenLoco/pull/4057) 已实现双向旋转。保留上游的两个动作，并兼容旧配置键名。

## Reviewable patches

Each entry is a local commit. No upstream pull request is implied. To export a change, run `git format-patch -1 <commit> --stdout` from this repository. Test application against the stated upstream revision before review. The input patches share context and should be reviewed in order.

| Commit | Change and suggested regression check |
| --- | --- |
| `e478114` | Bounded writes and inline image measurement. Exercise embedded zero bytes, the final terminator and a destination shorter than one image token. |
| `54a1b71` | Make map panning rebindable. Verify focus and modal guards. The default WASD assignment and shifted legacy actions are fork preferences that can be separated when reviewing upstream. |
| `8bb76e3` | Capture SDL modifier state with each key press. Tap Shift + Return quickly, then try ordinary Return. Check that binding capture sees the original modifiers. The event-queue context includes this fork’s text-input work in `471767d`. |
| `144d854` | Keep the empty object sentinel out of YAML and reject malformed object names. Run ConfigObjects tests. This commit also touches the test file list added in `e478114`. |
| `adbe5bf` | Honour a short pan tap released before a frame poll. Apply after the pan and event changes. Check taps and held keys separately. |
| `1886399` | Interpret SDL folder picker results as UTF-8. Synchronise the callback before reading the directory. Check a folder with non-ASCII characters and cancellation. |

`471767d` and `6716085` contain the larger rendering, translation and in-game integration work. The object overrides apply to recognised original and OpenLoco objects. Custom objects retain their supplied strings. In-memory game text uses single bytes for native characters and three-byte sequences for additional BMP glyphs. Save-field lengths remain unchanged. Windows GDI rasterisation uses installed font families. The game data and font files remain external.
