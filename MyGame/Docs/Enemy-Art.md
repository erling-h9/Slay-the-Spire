# 怪物形象总览

当前素材库（`Resources/art/enemies`）保留 4 张基础怪物图 + 2 张最终首领图：

| 图片 | 对应敌人 | 使用位置 |
| --- | --- | --- |
| `diver.png` | 占位图 | `brute`；小啃兽、故障机器人、戒律钟僧、异鸟暂无专属立绘，暂借此图 |
| `crab.png` | 潮湿海螺 | `wet_conch`；下水道蚌、鬼祟珊瑚群暂无专属立绘，暂借此图 |
| `big_slime.png` | 大史莱姆 | 普通战 `big_slime`，二阶段分裂成小史莱姆 |
| `small_slime.png` | 小史莱姆 | 大史莱姆的分裂形态 |
| `boss_bear.png` | 熊大 | 奶龙路线的最终首领 `boss_bear` |
| `boss_gojo.png` | 五条悟 | 宿傩路线的最终首领 `boss_gojo` |

说明：

- 普通战只轮换 B/A 已定义的普通怪物：小啃兽（`biter_first`+`biter_second`，成对出现）、故障机器人（`fault_robot`）、大史莱姆（`big_slime`）、潮湿海螺（`wet_conch`）、下水道蚌（`sewer_clam`）、普通小怪（`brute`）。
- 两个角色的最终首领机制完全共用同一套实现（200 生命、四回合循环），只是 id、名称和贴图不同：奶龙面对熊大（`boss_bear`），宿傩面对五条悟（`boss_gojo`）。
- 精英战从 B 设计的三个精英中轮换：鬼祟珊瑚群（`eerie_coral`）、戒律钟僧（`bell_monk`）、异鸟（`strange_bird`）。
- 不再保留 C 侧新增的 `angler`、`cultist`、`jelly`、`plant`、`squid`、`whale` 以及 `boss_bear`、`boss_gojo` 怪物定义与图片。
