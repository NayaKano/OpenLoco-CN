# OpenLoco patches

OpenLoco-CN 26.12.1 uses [OpenLoco 9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b), shortly after [v26.12](https://github.com/OpenLoco/OpenLoco/releases/tag/v26.12). The original fork used [0434ea1](https://github.com/OpenLoco/OpenLoco/commit/0434ea15b125649a7b3c0927b901f09bbcf7c578).

Export a patch with `git format-patch -1 <commit>`. Review the keyboard changes in order. They share code with [Chinese text input](https://github.com/NayaKano/OpenLoco-CN/commit/63a0ec78ea9ad1d641e6eafd8fb82c2a0737b3db) and use [OpenLoco’s rotation shortcuts](https://github.com/OpenLoco/OpenLoco/pull/4057).

| Commit | Change |
| --- | --- |
| [b1bd62d](https://github.com/NayaKano/OpenLoco-CN/commit/b1bd62d4ed2162f75b286f50257143e2497d61ad) | Limit string writes and fix inline image widths. |
| [969eca7](https://github.com/NayaKano/OpenLoco-CN/commit/969eca794e4f6951990ca087baa0e87538b51e13) | Allow custom pan keys. Pause panning in dialogs and text fields. |
| [cf2f72f](https://github.com/NayaKano/OpenLoco-CN/commit/cf2f72f556b75c431aa5ee715ba59053dbffa116) | Keep modifiers with queued key presses. |
| [50ba9b4](https://github.com/NayaKano/OpenLoco-CN/commit/50ba9b476e069a09d2c3df3723de19f5b6776226) | Validate object names and skip empty names in YAML. Tests depend on `b1bd62d`. |
| [5473f77](https://github.com/NayaKano/OpenLoco-CN/commit/5473f77e39d8fcba0f4ec48e4093bede38599d34) | Catch taps between keyboard polls. |
| [6a243b7](https://github.com/NayaKano/OpenLoco-CN/commit/6a243b73d103a8c98ed3d1cfeabee3150ca10e5b) | Wait for the SDL folder picker and read its UTF-8 path. |

## Chinese text

Windows draws missing glyphs with GDI. Each extra BMP character takes three bytes in fixed-size fields. [Object translations](https://github.com/NayaKano/OpenLoco-CN/commit/79c96f8166eab7c6471df13b963820c5c2485e68) leave custom objects unchanged.

[Chinese translations](https://github.com/OpenLoco/OpenLoco/pull/979) · [Missing glyphs](https://github.com/OpenLoco/OpenLoco/issues/2041) · [Game assets](https://github.com/OpenLoco/OpenLoco/issues/4140) · [Korean text rendering](https://github.com/OpenLoco/OpenLoco/pull/3964)
