# Windows 版

[下载 Windows x64 版](https://github.com/NayaKano/OpenLoco-CN/releases/latest) · [English](#english) · [截图](images/)

先安装《Chris Sawyer's Locomotion》。把中文版解压到单独的目录，运行 `OpenLoco.exe`。如需手动指定原版目录，选包含 `Data`、`ObjData` 和 `Scenarios` 的那一层。

在“选项”里切换语言、调整缩放或改键。中文显示成方框时，安装 Windows 简体中文字体后重启游戏。

`WASD` 或方向键平移地图，`Enter` 顺时针旋转，`Shift + Enter` 逆时针旋转。用左上角的磁盘菜单存档，按左 `Ctrl + S` 截图。

## 更新与回退

配置和存档默认在 `%APPDATA%\OpenLoco-CN`。可将 `OPENLOCO_CN_USER_DIR` 设为其他目录的绝对路径。

更新前备份配置和存档，保留旧版。把新版解压到新目录，用存档副本试运行。回退时恢复备份，用旧版读档。

## 兼容性

- 少数生僻字可能显示不全，自定义对象和旧消息可能保留原文。跨版本读档时，中文名称可能乱码。
- OpenGraphics 0.1.13 的 EXLRC1 和 EXLRC2 可能缺少转向架图像。
- Windows 版未签名，下载后可用发布页的 `SHA256SUMS.txt` 校验。

## English

Install Chris Sawyer's Locomotion. Extract the [ZIP](https://github.com/NayaKano/OpenLoco-CN/releases/latest) to a separate folder and run `OpenLoco.exe`. Select the original game folder if prompted. For English, open **选项** and use the first dropdown on the globe tab.

Back up `%APPDATA%\OpenLoco-CN` and any custom save folder. Extract each update to a new folder and test a copy of your save. To roll back, restore the backup and use the old build.

Other builds may misread Chinese names. Two optional OpenGraphics vehicles, EXLRC1 and EXLRC2, may lack bogie images. The Windows build is unsigned. Verify the ZIP against `SHA256SUMS.txt`.

[编译 / Build](BUILD.md) · [补丁 / Patches](UPSTREAM.md)
