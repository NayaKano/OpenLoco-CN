# Windows

## 安装与设置

安装《Chris Sawyer's Locomotion》，将[中文版](https://github.com/NayaKano/OpenLoco-CN/releases/latest)解压到单独的目录，运行 `OpenLoco.exe`。如果没有自动找到原版，选中包含 `Data`、`ObjData` 和 `Scenarios` 的安装目录。

在“选项”里可以切换语言、调整界面缩放和修改快捷键。中文显示为方框时，请先安装 Windows 简体中文字体，再重启游戏。

`WASD` 或方向键平移，`Enter` 顺时针旋转，`Shift + Enter` 逆时针旋转。用磁盘菜单保存游戏，左 `Ctrl + S` 截图。

## 存档与更新

默认配置和存档在 `%APPDATA%\OpenLoco-CN`。如需分开使用多套配置，可将 `OPENLOCO_CN_USER_DIR` 设为绝对路径。

更新前备份配置和存档，保留旧版目录。把新版解压到新目录，用存档副本试运行。回退时换回旧版并恢复备份。其他版本可能无法正确显示存档里的汉字。

Windows 版未签名，可用发布页的 `SHA256SUMS.txt` 校验下载文件。部分生僻字可能无法显示，自定义对象和旧消息可能保留原文。OpenGraphics 0.1.13 的可选车辆 EXLRC1、EXLRC2 可能缺少转向架图像。

## English

Install Chris Sawyer's Locomotion and extract [OpenLoco-CN](https://github.com/NayaKano/OpenLoco-CN/releases/latest) to a separate folder. Run `OpenLoco.exe` and select the original game folder if prompted. To switch to English, open **选项**, select the globe tab and use the first dropdown.

Back up `%APPDATA%\OpenLoco-CN` and any custom save folder before updating. Keep the old build and test a copy of your save in the new one. To roll back, restore the backup and use the old build. Other builds may display Chinese names incorrectly.

The Windows build is unsigned. Check the ZIP against `SHA256SUMS.txt` on the release page. The optional OpenGraphics vehicles EXLRC1 and EXLRC2 may lack bogie images.

[编译 / Build](BUILD.md) · [上游改动 / Patches](UPSTREAM.md) · [截图 / Screenshots](images/) · [26.12.1 测试记录 / Tests](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/docs/QA.md)
