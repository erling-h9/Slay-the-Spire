# 怪物形象总览

敌人机制、id、数值和遭遇编排以队友合入的 `EntityDatabase.h` 与 `CharacterPresets.h` 为准；`art/enemies` 中的图片只作为素材映射，不改变敌人机制。

| 图片 | 对应敌人 | 使用位置 |
| --- | --- | --- |
| `diver.png` | `brute`（深渊潜水者） | 普通战轮换 |
| `crab.png` | `wet_conch`（潮湿海螺） | 普通战轮换 |
| `big_slime.png` | `big_slime`（大史莱姆） | 普通战轮换，二阶段分裂 |
| `small_slime.png` | `small_slime`（小史莱姆） | 大史莱姆分裂形态 |
| `centipede.png` | `biter_first`（小啃兽·第一只） | 普通战成对遭遇 |
| `werewolf.png` | `biter_second`（小啃兽·第二只） | 普通战成对遭遇 |
| `jelly.png` | `sewer_clam`（下水道蚌） | 普通战轮换 |
| `whale.png` | `fault_robot`（故障机器人） | 普通战轮换 |
| `angler.png` | `strange_bird`（异鸟） | 精英战轮换 |
| `cultist.png` | `bell_monk`（戒律钟僧） | 精英战轮换 |
| `plant.png` | `eerie_coral`（鬼祟珊瑚群） | 精英战轮换 |
| `squid.png` | 备用素材 | 当前未使用 |
| `boss_bear.png` | 熊大 | 奶龙路线最终首领 |
| `boss_gojo.png` | 五条悟 | 宿傩路线最终首领 |

说明：

- 普通战轮换：小啃兽双人组、故障机器人、大史莱姆、潮湿海螺、下水道蚌、普通小怪。
- 精英战轮换：鬼祟珊瑚群、戒律钟僧、异鸟。
- 小啃兽按队友文档成对出场；大史莱姆分裂时继续使用 `small_slime.png`。
- 两个角色的最终首领共用同一套首领机制，仅 id、名称和图片不同。
- C 侧此前按图片自建的 `angler`、`cultist`、`jelly`、`plant`、`squid`、`whale` 怪物定义不再使用，图片仅作为素材复用。
