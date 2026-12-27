# C 部分 AI 使用说明

## 一、记录范围

- 项目：程序设计范式期末项目（选题三，参考《杀戮尖塔》）
- 成员：C（界面与场景流程、战斗表现、地图、存档、美术资源接入）
- AI 工具：DeepSeek Harness，模型 deepseek-flash
- 会话时间：2026-12-07 至 2026-12-27
- 原始对话记录：`C-AI对话记录-整理版.md`（由当前 Harness 会话日志导出并脱敏，保留用户消息与 AI 最终文字回复）
- 整理后的需求记录：`C-AI需求实现整理稿.md`
- 答辩讨论材料：`C-AI答辩问答.md`

本文件仅说明 C 负责的 UI、场景和美术资源接入部分中 AI 参与的范围。A 的战斗规则、B 的卡牌/敌人内容、D 的联机网络主要以队友提交为准；AI 在这些部分只做了必要的界面接线、合并冲突处理和验证，没有把队友的机制改写为 C 的版本。

## 二、AI 参与的文件与模块

| 模块 | 文件 | AI 参与内容 |
| --- | --- | --- |
| 主菜单与导航 | `Classes/scene/MainMenuScene.cpp/.h`、`Classes/scene/SceneRouter.cpp/.h` | 主菜单布局、背景与 Logo、动态「继续游戏/新游戏」按钮、菜单缩放、场景跳转 |
| 角色选择 | `Classes/scene/CharacterSelectScene.cpp/.h` | 选角界面、角色信息展示、开局进度初始化 |
| 地图 | `Classes/scene/MapScene.cpp/.h`、`Classes/scene/MapNodeView.cpp/.h`、`Classes/scene/MapViewData.cpp/.h` | 多路线地图布局、滚动与节点状态、节点图标、精英层与精英标识、地图进度保存 |
| 战斗场景 | `Classes/scene/BattleScene.cpp/.h` | 敌人与角色显示、意图显示、奖励界面、胜负界面、战斗快照、随机遭遇接线、Boss 入口接线 |
| 战斗特效 | `Classes/ui/BattleFx.cpp/.h` | 斩击、火花、冲击、血花、屏幕闪白、震屏 |
| 角色/敌人展示 | `Classes/ui/EntityView.cpp/.h` | 角色与敌人立绘显示、受击反馈、状态与意图展示接线 |
| 卡牌显示 | `Classes/ui/CardView.cpp/.h`、`Classes/ui/CardText.cpp/.h` | 卡面显示、升级卡面加载、费用覆盖、升星标记、卡牌描述生成 |
| 牌组/休息/宝箱 | `Classes/scene/DeckScene.cpp/.h`、`Classes/scene/RestScene.cpp/.h`、`Classes/scene/TreasureScene.cpp/.h` | 升级牌展示、锻造列表与升级回调、休息/宝箱保存 |
| 图鉴 | `Classes/scene/CompendiumScene.cpp/.h` | 角色技能牌图鉴与分页展示 |
| 冒险存档 | `Classes/scene/RunProgress.h`、`Classes/scene/RunSave.cpp/.h` | 存档序列化、读取、初始遗物迁移、战斗开始快照 |
| 设置界面 | `Classes/app/SettingsLayer.cpp/.h` | 移除音量项、显示模式与全屏开关 |
| 角色和敌人图片配置 | `Classes/scene/CharacterPresets.h` | 角色/敌人图片映射、初始遗物配置、普通/精英遭遇池接线 |
| 构建配置 | `CMakeLists.txt` | 新增场景与存档源文件的构建配置 |
| 卡牌升级卡面 | `Resources/art/cards/full/*_up.png` | 53 张升级卡面的程序化生成（基于原卡面和升级描述） |
| Boss 透明立绘 | `Resources/art/enemies/boss_bear.png`、`Resources/art/enemies/boss_gojo.png` | 对用户提供的图片做去背景和裁边，保留完整角色 |
| 项目文档 | `Docs/Battle-UI.md`、`Docs/Enemy-Art.md`、`Docs/C-AI*.md` | 界面规则、敌人素材映射和 AI 使用说明 |

### 明确不属于 C 侧 AI 自动生成的内容

- `Classes/network/` 的联机通信、房间同步、BattleSync 等代码由 D 完成，AI 只做了合并、编译和测试验证。
- 最终 `Classes/content/EntityDatabase.h` 中的敌人机制、数值与意图以队友合入的 `feat/content-b`/`main` 版本为准；C 侧没有保留按图片自建的敌人定义。
- 卡牌数据库、战斗规则主体、遗物系统规则以 A/B 提交为准；C 侧主要处理界面显示、存档和素材映射。
- 敌人图片、Boss 原图、卡牌原图、背景等来自用户或队友提供的素材；AI 仅做去背、裁边、升级卡面重绘等处理。

## 三、答辩前必须能够解释的逻辑

### 1. 主菜单

- 为什么有存档时显示「继续游戏」和「新游戏」，没有存档时显示「开始游戏」？
- `SceneRouter` 如何切换场景，为什么保存/加载时不重建战斗规则？
- 面板尺寸和各按钮间距如何调整？

### 2. 地图

- `MapViewData` 如何保证从起点到 Boss 走 16 个节点，同时存在多条路线？
- 为什么地图使用固定随机种子？这样每次回到地图不会改变已经看到的地图。
- 精英层如何按 3~5 层间隔随机选择？为什么整层标注能保证每条路线都经过精英？
- 普通/精英/Boss 节点类型在什么地方决定，为什么不会因为随机怪物而改变？

### 3. 随机遭遇与战斗快照

- `encounterForBattle()` 与 `eliteEncounterForBattle()` 的随机池分别是什么？
- 为什么进入节点后要保存 `pendingBattle`、`pendingElite`、`pendingBoss`？
- 为什么战斗开始时要保存 `battleEnemyIds`，重试时不再调用随机函数？
- 战斗快照保存了哪些字段？为什么连 `battlesFought`、`sukunaFingerCount` 也要恢复？
- 为什么击败后要清空快照，而失败/退出时不能清空？

### 4. 卡牌升级

- 升级描述为什么要预渲染成 `<id>_up.png`，而不是在运行时盖一个框？
- `CardView` 如何优先加载升级卡面，并在缺失时回退到原卡面？
- `RestScene` 如何确保只有未升级牌出现在锻造列表？
- 为什么锻造预览不能直接显示升级后的牌面？之前的显示问题是什么？
- 宿傩手指的随机升级属于队友遗物效果，为什么它只升级尚未升级的攻击牌？

### 5. 奖励界面

- 为什么奖励界面要隐藏敌人立绘？
- 为什么 `CardView` 的悬停层级要使用 `_baseZ`，不能固定成手牌序号？
- 奖励选牌、跳过奖励、返回地图的流程分别做了什么？

### 6. 特效

- 多段斩击如何按牌面伤害/段数决定次数？
- 为什么斩击采用“两段一波”的错开方式？
- 血花、火花、冲击、闪白、震屏分别在什么事件触发？

### 7. 队友内容接入

- 为什么敌人的外观图片和机制定义要分离？
- C 侧只修改 `CharacterPresets.h` 的图片路径和遭遇池，没有改 `EntityDatabase` 机制，这一点如何证明？
- `feat/content-b` 合入后，敌人的 `getFinalBossDefinition(characterId)`、故障机器人、小啃兽双人联动等规则分别由谁维护？

## 四、验证记录

- Debug / Release 构建通过。
- 合并队友最新提交前，`NetworkTests` 的 5 个旧用例全部通过；合并最新联机地图后新增了 `mapStartsWithFullHealthAndRestWorks`，其断言“休息处必须在起点选项”，而最新地图把休息处随机放在每 5 层内（当前固定种子地图的休息处在第 4、7、14 层），因此该用例失败；地图本身包含休息处，C 侧没有修改队友的地图生成逻辑。
- `CoopBattleTests`：通过。
- `TransportTests`：通过。
- 实际界面验证：
  - 主菜单继续游戏/新游戏入口；
  - 地图多路线、滚动和精英标记；
  - 升级卡面显示、锻造列表过滤；
  - 奖励界面悬停与选牌；
  - 战斗失败重试、主动退出后继续时的状态与敌人恢复；
  - Boss 图片、联机合并后的构建启动。

## 五、说明

原始对话记录使用真实 Harness 会话日志导出，没有把原话改写成不存在的技术讨论。需求实现整理稿和答辩问答是**根据真实对话与最终代码后做整理**，不是声称用户在当时说过那些精确技术表述。
