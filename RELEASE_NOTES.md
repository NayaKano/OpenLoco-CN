# OpenLoco-CN 26.12.1

[Windows x64](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/OpenLoco-CN-26.12.1-windows-x64.zip) · [SHA-256](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/SHA256SUMS.txt) · [English installation](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/README.en.md)

非官方中文增强版。需要自行安装 Chris Sawyer’s Locomotion。解压完整 Windows 包到独立目录，双击 OpenLoco.exe。初次运行可选择包含 Data、ObjData 和 Scenarios 的原版目录。

- 同步至 OpenLoco 主线 9ef2cd2，包含高像素密度显示、窗口缩放后工具栏布局等修正。
- 简体中文和英式英语对齐 2,490 个语言键。750 组对象的 1,043 个文本槽覆盖 45 组原版场景标题与说明，以及载具、货物、产业、轨道、车站、信号机等。
- Windows 系统字体按需绘制汉字。改善混排、长文本换行、截断、列表行距、日期和输入法焦点。修复中文文件名的存档与截图。
- WASD 平移可改键，保留方向键。Enter 和 Shift + Enter 双向旋转。文本输入、改键和模态窗口避免触发平移。
- 默认使用独立配置目录。升级前请备份存档，保留旧程序与配置，使用副本测试。
- 兼容性范围以 Windows x64 和简体中文为主。个别罕用字符依赖系统字体，扩展区生僻字及任意表情不在支持范围内。地图地名、专名、自定义对象和已生成的旧消息可能保留原文。OpenGraphics 0.1.13 中两件可选 LFT 车辆对象 EXLRC1、EXLRC2 会报告转向架图像不足，相关图像可能缺失。

## English summary

Unofficial Windows x64 build based on [OpenLoco master 9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b). Install the original game separately. Extract the Windows ZIP, run OpenLoco.exe and select the original game directory if prompted. The first dropdown on the globe tab under 选项 switches to English.

This release provides Simplified Chinese UI and object text, system-font rendering, IME and mixed-script editing, configurable WASD panning, two-way rotation and a separate Windows profile. Back up your saves before upgrading. Extended text may not round-trip to other builds. Two optional OpenGraphics LFT vehicles may have missing bogie images. The matching OpenAL Soft source and build recipe are provided separately.

[验收记录 / QA](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/docs/QA.md) · [第三方许可 / Notices](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/THIRD_PARTY.md)
