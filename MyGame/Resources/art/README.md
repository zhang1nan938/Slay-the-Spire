# 美术资源说明

界面代码在文件缺失时会自动回退到程序化绘制，因此下面任何一张图被删掉都不会导致崩溃，只是观感变差。

| 文件 | 用途 | 来源 / 许可 |
| --- | --- | --- |
| `menu/bg_menu.jpg` | 主菜单整张背景（16:9） | 组员提供，仅用于课程演示；版权归原权利人，正式发布前请替换为自制或已授权素材 |
| `menu/logo_title.png` | 英文标题字（金色渐变 + 黑描边） | 由 `tools/gen_logo_en.py` 用系统字体生成，可自由修改 |
| `map/bg_map.png` | 地图背景（暗绿、暗角） | 由 `tools/gen_art.py` 生成 |
| `map/icon_node_battle.png` | 战斗节点图标（剑） | 由 `tools/gen_art.py` 生成 |
| `map/icon_node_elite.png` | 精英节点图标（骷髅） | 由 `tools/gen_art.py` 生成 |
| `map/icon_node_rest.png` | 休息节点图标（篝火） | 由 `tools/gen_art.py` 生成 |
| `map/icon_node_treasure.png` | 宝箱节点图标 | 由 `tools/gen_art.py` 生成 |
| `map/icon_node_boss.png` | 首领节点图标（火焰） | 由 `tools/gen_art.py` 生成 |

字体 `Resources/fonts/NotoSansSC-Regular.otf` 使用 SIL Open Font License 1.1，可随程序分发。

参考素材（Slay the Web 开源项目 `public/images`）只用于风格参考，没有直接拷贝进本仓库。
