# 怪物形象总览

总览图：`Docs/design/design-enemies.png`

当前素材库（`Resources/art/enemies`）共有 10 张怪物图：

| 文件 | 名称 | 当前用途 |
| --- | --- | --- |
| `diver.png` | 深渊潜水者 | 普通战第 1 场，`brute` 的显示名与形象 |
| `crab.png` | 潮湿海螺 | 普通战第 2 场，`wet_conch` |
| `big_slime.png` | 大史莱姆 | 普通战第 3 场；二阶段会分裂成小史莱姆 |
| `small_slime.png` | 小史莱姆 | 普通战第 4 场；同时也是大史莱姆的分裂形态 |
| `angler.png` | 鮟鱇 | 普通战轮换第 5 场，`angler` |
| `cultist.png` | 邪教徒 | 精英战轮换，`cultist`；暂兼作 `bell_monk` 的占位立绘 |
| `jelly.png` | 水母 | 普通战轮换第 6 场，`jelly` |
| `plant.png` | 植物 | 精英战轮换，`plant` |
| `squid.png` | 乌贼 | 精英战轮换，`squid`；暂兼作 `eerie_coral` 的占位立绘 |
| `whale.png` | 鲸 | 精英战轮换，`whale` |

说明：

- 普通战使用 6 种基础怪物轮换：深渊潜水者、潮湿海螺、大史莱姆、小史莱姆、鮟鱇、水母。
- 精英战轮换 6 种怪物：邪教徒、植物、乌贼、鲸，以及 B 设计的戒律钟僧（`bell_monk`）和鬼祟珊瑚群（`eerie_coral`）；后两者暂无专属立绘，暂借邪教徒/乌贼图。精英和普通怪不共用形象。
- 大史莱姆分裂时仍会生成两只小史莱姆；小史莱姆本身也作为独立普通敌人出现。
- 地图的精英 / 首领节点已有独立的 Boss 形象与 Boss 遭遇数据：奶龙路线最终 Boss 为熊大，宿傩路线最终 Boss 为五条悟。
