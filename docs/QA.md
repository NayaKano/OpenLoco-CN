# OpenLoco-CN 26.12.1 · Windows x64 验收记录

2026-12-31 在 Windows x64 上使用本机已安装的 Steam 版 Chris Sawyer’s Locomotion 进行实机测试。每轮测试使用单独的配置目录和存档副本。可执行文件的构建提交为 `7dd32ac`，其后只补充分发脚本、许可和文档。下表区分开发回归与发行包复测。

## 构建与自动化

| 检查 | 结果 |
| --- | --- |
| Visual Studio 2022、v143、x64、Release | 从干净构建目录完成编译与链接。CTest 143 项全部通过。 |
| [语言检查](../scripts/check-zh.py) | en-GB 和 zh-CN 共 2,490 对语言键。逐项检查格式标记顺序、重复键、缺失文本和损坏字符。 |
| 对象文本 | 750 组对象、1,043 个文本槽通过检查。包括 45 组场景名称与说明、28 组货物和 22 组产业。 |
| [打包](../scripts/package-windows.py) | Windows ZIP 共 287 个文件。244 个对象逐个比对 [OpenGraphics 0.1.13](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13) 原始压缩包。核对语言文件、运行库和许可。 |

## 开发期间的实机回归

- 在 960×640 至 2048×1280 的窗口中检查界面，覆盖 100%、150%、200% 缩放。查看主菜单、区域设置、场景目标、车站、车辆、线路、财务、轨道与信号选择窗口，检查中英文混排、截断和换行。
- 在运行中的地图上切换简体中文、英语，再切回简体中文。检查货币与站名刷新。用微软拼音输入汉字，确认输入框焦点期间不会平移地图，关闭后恢复。
- 检查 WASD 平移及 Enter、Shift + Enter 旋转。把向右平移从 D 改到 F7 后重启。原键不再平移，F7 与其余三个方向键位按预期生效。
- 在“天气世界”的 Sunnyside 建立两座公交站，购买 Vulcan VSD 巴士，编排两站顺序并放车发车。观察乘客上车、到站和营业收入，保存正在运营的线路。下图是开发回归中另一趟车的财务记录。

![开发回归中的一趟客运记录](images/finance.png)

## 从压缩包独立运行

1. 在新建的中文路径下解压候选包，使用空配置启动。程序自动找到 Steam 资源，首次窗口为 2048×1280，缩放 200%。选择“天气世界”，确认目标为运送 500 名乘客。用拼音修改姓名，退出输入框后按 D 平移，保存 `天气世界.SV5`。
2. 重新打包后逐文件比对，差异仅为 Markdown 换行。把下面校验值对应的最终 ZIP 解压到另一个新目录，用空配置启动，确认菜单能正常显示。改为 1280×960、150% 缩放，再用新进程读取上一步的存档副本，核对姓名、公司、日期和金额。
3. 另起进程读取两站线路存档副本。确认停站顺序和车辆移动。1950 年 6 月 8 日的财务页显示本趟运送 **14 名乘客，行驶 11 格，用时 6 天，收入 £226**。公司现金从 £72,972 增至 £73,198。
4. 按左 Ctrl + S，确认游戏在中文目录生成 `天气世界.png` 并通过 PNG 解码校验。三个终验进程正常退出。

Windows ZIP 的 SHA-256 为 `1c4f13861de9ed93e4533674f75b00137e6a4d4f1c78bcd161364def0bb84c91`。可下载 [校验文件](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/SHA256SUMS.txt) 或参考[构建步骤](BUILD.md)复测。

## 范围与已知问题

本轮实测集中在简体中文、英语和公交运营。45 组原版场景均检查了文本，未逐关通关。声音测试使用 OpenAL Soft 空输出驱动，只验证初始化。两件可选的 OpenGraphics LFT 对象 EXLRC1、EXLRC2 有转向架图像数量警告，使用这些车辆时可能缺图。部分扩展汉字、第三方对象和旧消息的显示限制见[版本说明](../RELEASE_NOTES.md)。

## English summary

The clean Windows x64 Release build passed 143 tests. Automated checks covered 2,490 paired language keys and 1,043 text slots across 750 objects. Manual tests covered Simplified Chinese and English, IME focus, rebinding, rotation, station construction, bus orders and revenue. The final ZIP was extracted into a new directory with a separate profile. Fresh processes restored a Chinese save and a two-stop bus service, which delivered 14 passengers for £226. The in-game screenshot decoded successfully. Audio used a null driver. We did not play through every scenario. Two optional OpenGraphics vehicles can lack bogie images.
