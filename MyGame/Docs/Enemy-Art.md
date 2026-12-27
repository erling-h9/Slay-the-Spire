# 怪物形象总览

总览图：`Docs/design/design-enemies.png`

敌人机制与定义以队友合入的 `EntityDatabase.h` 为准；`art/enemies` 中的图片只是素材占位，不决定敌人的数值或行为。

| 图片 | 对应敌人 | 使用位置 |
| --- | --- | --- |
| `diver.png` | `brute`（深渊潜水者） | 普通战轮换 |
| `crab.png` | `wet_conch`（潮湿海螺） | 普通战轮换 |
| `big_slime.png` | `big_slime`（大史莱姆） | 普通战轮换 |
| `small_slime.png` | `small_slime`（小史莱姆） | 大史莱姆分裂形态 |
| `centipede.png` | `biter_first`（小啃兽·第一只） | 普通战成对遭遇 |
| `werewolf.png` | `biter_second`（小啃兽·第二只） | 普通战成对遭遇 |
| `jelly.png` | `sewer_clam`（下水道蚌） | 普通战轮换 |
| `whale.png` | `fault_robot`（故障机器人） | 普通战轮换 |
| `angler.png` | `strange_bird`（异鸟） | 精英战轮换 |
| `cultist.png` | `bell_monk`（戒律钟僧） | 精英战轮换 |
| `plant.png` | `eerie_coral`（鬼祟珊瑚群） | 精英战轮换 |
| `squid.png` | 备用素材 | 当前未使用 |

说明：

- 普通战按 `encounterForBattle()` 轮换：小啃兽双人组、深渊潜水者、潮湿海螺、大史莱姆、下水道蚌、故障机器人。
- 精英战按 `eliteEncounterForBattle()` 轮换：异鸟、戒律钟僧、鬼祟珊瑚群。
- 小啃兽按 B 的文档成对出场：`biter_first` 使用骨蜈蚣素材，`biter_second` 使用翼狼素材。
- 大史莱姆分裂时生成小史莱姆，继续使用 `small_slime.png`。
- 最终 Boss 使用独立素材：奶龙路线为熊大，宿傩路线为五条悟。
