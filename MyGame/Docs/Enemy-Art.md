# 怪物形象总览

总览图：`Docs/design/design-enemies.png`

当前素材库（`Resources/art/enemies`）共有 10 张怪物图：

| 文件 | 名称 | 当前用途 |
| --- | --- | --- |
| `diver.png` | 深渊潜水者 | 普通战第 1 场，`brute` 的显示名与形象 |
| `crab.png` | 潮湿海螺 | 普通战第 2 场，`wet_conch` |
| `big_slime.png` | 大史莱姆 | 普通战第 3 场；二阶段会分裂成小史莱姆 |
| `small_slime.png` | 小史莱姆 | 普通战第 4 场；同时也是大史莱姆的分裂形态 |
| `angler.png` | 鮟鱇 | 普通战第 5 场，`angler` |
| `cultist.png` | 邪教徒 | 普通战第 6 场，`cultist` |
| `jelly.png` | 水母 | 普通战第 7 场，`jelly` |
| `plant.png` | 植物 | 普通战第 8 场，`plant` |
| `squid.png` | 乌贼 | 普通战第 9 场，`squid` |
| `whale.png` | 鲸 | 普通战第 10 场，`whale` |

说明：

- 单怪规则下，10 种普通怪物按 `battlesFought` 轮换出现；每场一只，一场战斗结束进入下一场。
- 大史莱姆分裂时仍会生成两只小史莱姆；小史莱姆本身也作为独立的第 4 场敌人出现。
- 地图的精英 / 首领节点已有独立的 Boss 形象与 Boss 遭遇数据：奶龙路线最终 Boss 为熊大，宿傩路线最终 Boss 为五条悟。
