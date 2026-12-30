# OpenLoco-CN

[English](README.en.md) · [Windows x64 下载](https://github.com/NayaKano/OpenLoco-CN/releases/latest) · [版本说明](RELEASE_NOTES.md) · [编译](docs/BUILD.md)

这是 [OpenLoco](https://github.com/OpenLoco/OpenLoco) 的非官方中文增强分支。默认使用简体中文，保留英文和其他上游语言。需要自行安装 **Chris Sawyer’s Locomotion**。原版游戏、音乐和字体均不在发行包内。

![区域与货币设置](docs/images/regional.png)
![公交线路的客运收入](docs/images/finance.png)

## 第一次运行

1. 从 [Steam](https://store.steampowered.com/app/356430/) 或 [GOG](https://www.gog.com/game/chris_sawyers_locomotion) 等合法渠道安装原版。已有安装可直接使用。
2. 下载 [OpenLoco-CN-26.12.1-windows-x64.zip](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/OpenLoco-CN-26.12.1-windows-x64.zip)，将整个文件夹解压到独立目录。保留 `OpenLoco.exe`、`OpenAL32.dll` 和 `data` 的相对位置。GitHub 自动生成的 Source code 压缩包供开发者使用。
3. 双击 `OpenLoco.exe`。程序会检查常见安装位置。若出现选择框，请选同时包含 `Data`、`ObjData` 和 `Scenarios` 的原版根目录，可用 `Data\g1.DAT` 确认。不要只选 Data 子目录。
4. 点主菜单左侧的地球图标，选择“新手”里的“天气世界”。第一条公交线路可以在城镇的两段直路上分别放公交站，购买公交车，在线路页依次点两个站名，然后放车并点击红旗发车。

如果中文出现方框，请在 Windows 的语言选项中安装简体中文字体并重启游戏。优先使用微软雅黑，缺字时查找其他系统字体。无需复制 `ch.dat`。字号可在“选项 → 显示 → 界面缩放”调整。进入“选项 → 区域”可切换 English (UK) 或 English (US)。

## 常用操作

| 操作 | 默认键 |
| --- | --- |
| 上、左、下、右平移 | W、A、S、D 或方向键 |
| 顺时针、逆时针旋转 | Enter、Shift + Enter |
| 放大、缩小 | Page Down、Page Up 或滚轮 |
| 水面、机场、车站列表、码头 | Shift + W、Shift + A、Shift + S、Shift + D |
| 截图 | 左 Ctrl + S |
| 保存 | 左上角磁盘菜单 → 保存游戏 |

“选项 → 控制 → 自定义键位”可改键。命名框支持中文输入法、粘贴和按整字删除。姓名等字段保留原游戏字节上限，常用汉字占三个字节。模型代号、地名、人物名和曲名通常保留原文。

![游戏中的缩放和旋转快捷键](docs/images/keys.png)

## 存档、升级与回退

- 默认配置在 `%APPDATA%\OpenLoco-CN\openloco.yml`，存档和截图默认在同目录的 `save`、`screenshots`。可用绝对路径环境变量 `OPENLOCO_CN_USER_DIR` 指定独立配置目录。
- 升级前退出游戏，备份整个配置目录和自选的存档目录。解压新版到新目录，保留旧版。迁移上游或旧中文分支存档时，先复制一份测试，另存新文件。自定义对象需自行安装。
- 回退时退出新版，使用旧程序与备份配置、存档。中文扩展字符采用本分支的编码，其他版本可能无法正确显示。旧分支中已经存成问号的文本无法自动还原。
- 程序未附加商业代码签名。可在下载目录执行 `Get-FileHash .\OpenLoco-CN-26.12.1-windows-x64.zip -Algorithm SHA256`，与同一版本的 [SHA256SUMS.txt](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/SHA256SUMS.txt) 比对。

## 来源与许可

基于上游 [v26.12](https://github.com/OpenLoco/OpenLoco/releases/tag/v26.12) 之后的 [9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b)。本分支的 26.12.1 是独立版本号。源代码沿用 [MIT](LICENSE)，感谢 [OpenLoco 贡献者](CONTRIBUTORS.md)。游戏名称、商标和原版资源的权利归各自权利人。本项目与原开发商、发行商和上游团队没有官方关联。

[第三方许可](THIRD_PARTY.md) · [可独立复审的改动](docs/UPSTREAM.md) · [测试范围](https://github.com/NayaKano/OpenLoco-CN/blob/main/docs/QA.md)
