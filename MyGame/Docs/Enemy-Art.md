# 怪物形象总览

当前素材库（`Resources/art/enemies`）只保留 4 张基础怪物图：

| 文件 | 名称 | 当前用途 |
| --- | --- | --- |
| `diver.png` | 深渊潜水者（占位） | `brute`；小啃兽、戒律钟僧、异鸟暂无专属立绘，暂借此图 |
| `crab.png` | 潮湿海螺 | `wet_conch`；下水道蚌、鬼祟珊瑚群暂无专属立绘，暂借此图 |
| `big_slime.png` | 大史莱姆 | 普通战 `big_slime`，二阶段分裂成小史莱姆 |
| `small_slime.png` | 小史莱姆 | 大史莱姆的分裂形态 |

说明：

- 普通战只轮换 B/A 已定义的普通怪物：小啃兽（`biter_first`+`biter_second`，成对出现）、大史莱姆（`big_slime`）、潮湿海螺（`wet_conch`）、下水道蚌（`sewer_clam`）、普通小怪（`brute`）。
- 故障机器人（`fault_robot`）设计见 `Docs/Content-Enemies-A-Needs.md`，尚未写入 `EntityDatabase.h`，实现后再加入普通战轮换。
- 精英战从 B 设计的三个精英中轮换：鬼祟珊瑚群（`eerie_coral`）、戒律钟僧（`bell_monk`）、异鸟（`strange_bird`）。
- 不再保留 C 侧新增的 `angler`、`cultist`、`jelly`、`plant`、`squid`、`whale` 以及 `boss_bear`、`boss_gojo` 怪物定义与图片。
