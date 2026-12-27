# Slay the Spire 课程项目（双人远征）

程序设计范式课程项目，四人合作完成。游戏是一款受《杀戮尖塔》启发的单机 / 双人联机 roguelike 卡组构筑游戏，使用 **C++14、Cocos2d-x 3.17.2、Win32** 构建。

当前提交版本包含：

- 单机：奶龙 / 两面宿傩两名角色，选角、16 层多路线地图、普通 / 精英 / Boss 战斗、卡牌奖励、遗物、牌组、休息处、宝箱、图鉴、设置、存档与继续游戏；
- 联机：房主 / 队友协作、同步地图推进、普通 / 精英战斗、卡牌奖励、最终 Boss 和共同胜负；
- 美术与表现：暗金色卡牌界面、角色与敌人立绘、Boss 特殊形象、多段斩击与受击特效、升级卡面预渲染；
- 工程材料：构建脚本、控制台测试、开发文档和 AI 使用记录。

## 快速试玩

运行包必须**完整解压**，不能只复制 `MyGame.exe`。`MyGame.exe`、同目录 DLL 和 `Resources` 文件夹要放在一起。

1. 解压 `Slay-the-Spire-Win32.zip`；
2. 双击 `MyGame.exe`；
3. 主菜单选择「开始游戏」「继续游戏」或「联机对战」；
4. 单机：选择角色 → 在地图选择金色节点 → 战斗后选择奖励 → 继续前进；
5. 联机：一人创建房间并告知局域网 IPv4，另一人加入，双方选角并准备后由房主开始。

操作说明：

- 鼠标点击卡牌出牌，需要目标的攻击牌再点击敌人或使用当前目标；
- 点击「结束回合」让敌人行动；
- 牌组、遗物、图鉴等入口在主菜单和地图界面；
- `Esc` 或界面按钮可返回上一层 / 主菜单；
- 存档位置为 `%LOCALAPPDATA%\MyGame\run_save.txt`（由 Cocos 的 `FileUtils::getWritablePath()` 决定），战斗快照也保存在其中。

联机端口为 TCP `9527`。同机双开可使用 `127.0.0.1`，两台电脑需要使用房主当前活动网卡的局域网 IPv4；不要使用默认网关、VPN 或虚拟网卡地址。校园网隔离设备时可改用同一手机热点。

## 交付包内容

- `Slay-the-Spire-Project-Source.zip`：项目源文件（`MyGame/Classes`、`Resources`、`Docs`、`scripts`、`tests`、构建配置和 README）；
- `Slay-the-Spire-Win32.zip`：Windows Win32 完整运行包（`MyGame.exe`、运行所需 DLL、`Resources` 和必要的说明文档）；
- 三个交付物也可在 `Slay-the-Spire-Final-Package.zip` 中一并获取。

## 构建与开发

源码包的构建说明见 [MyGame/README.md](MyGame/README.md)。简要流程：

```powershell
cd MyGame
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

首次构建需要准备 Cocos2d-x 3.17.2；脚本支持自动获取引擎，或通过 `-EngineRoot` 指定已有 SDK。当前工程使用 Win32 x86 构建，请确保 Visual Studio 安装了 C++ 桌面开发、x86 工具链和 Windows SDK。

常用手动命令：

```powershell
cmake -S . -B build-local -G "Visual Studio 17 2022" -A Win32
cmake --build build-local --config Release --parallel 2
ctest --test-dir build-local -C Release --output-on-failure
```

Visual Studio 2026 可使用对应的生成器名称；CMake 4 配置旧引擎时可加 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`。可执行文件位于 `MyGame/build-local/bin/MyGame/Release/MyGame.exe`。

## 主要目录

```text
MyGame/
  Classes/
    app/        应用与设置界面
    battle/     战斗规则与牌堆
    content/    卡牌、敌人、遗物内容定义
    network/    联机通信、房间与协作战斗同步
    scene/      主菜单、选角、地图、战斗、奖励、休息、宝箱、图鉴、存档
    ui/         卡牌显示、角色/敌人视图、特效、通用控件
  Resources/    图片、字体、音频等运行时素材
  Docs/         规则、内容、联机、AI 使用记录和验收文档
  tests/        控制台测试
  scripts/      构建、获取引擎、打包脚本
  CMakeLists.txt
```

## 分工与内容边界

- **A**：战斗规则、牌堆与核心战斗逻辑；
- **B**：卡牌、敌人、遗物等内容与机制；
- **C**：界面、场景流程、地图、战斗表现、存档、特效和素材接入；
- **D**：联机通信、房间同步和联机测试。

C 侧只负责把队友已确定的敌人 / 卡牌 / 联机机制接入界面，不自行改写队友的数值与机制定义。当前版本的敌人定义以 `Classes/content/EntityDatabase.h` 的合入版本为准；C 侧图片映射集中在 `Classes/scene/CharacterPresets.h`。

## 测试

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -TestsOnly -BuildDir build-tests
```

或直接运行已生成的控制台测试。当前主要测试覆盖：

- `NetworkTests`：网络编解码、断线、重复请求、协作胜利、失败以及联机地图流程；
- `CoopBattleTests`：协作战斗、角色与奖励池；
- `TransportTests`：TCP 传输。

截至本次合并，`CoopBattleTests` 和 `TransportTests` 通过；`NetworkTests` 的 `mapStartsWithFullHealthAndRestWorks` 用例仍按“休息处必须在起点选项”做断言，但队友最新联机地图把休息处随机放在每 5 层内（当前固定种子地图的休息处在第 4、7、14 层），因此该用例失败，游戏地图流程本身包含休息处。该测试属于 D 侧联机地图的断言问题，C 侧没有改动地图生成逻辑。

## 文档

- [MyGame 开发、测试、联机与打包说明](MyGame/README.md)
- [双机联调步骤](MyGame/Docs/双机联调.txt)
- [当前内容与规则](MyGame/Docs/Content.md)
- [联机设计说明](MyGame/Docs/D联机设计.md)
- [战斗 UI 说明](MyGame/Docs/Battle-UI.md)
- [敌人素材映射](MyGame/Docs/Enemy-Art.md)
- [第三方与素材说明](MyGame/Docs/第三方与素材.md)
- [AI 使用说明（C 部分）](MyGame/Docs/C-AI使用说明.md)
- [AI 对话记录（C 部分）](MyGame/Docs/C-AI对话记录-整理版.md)
- [AI 需求实现整理稿（C 部分）](MyGame/Docs/C-AI需求实现整理稿.md)
- [AI 答辩问答（C 部分）](MyGame/Docs/C-AI答辩问答.md)

## 已知范围

- 当前内容以 `feat/ui-next` 与队友最新内容合并后的代码为准；历史说明中的旧状态以覆盖后的最终版本为准。
- 联机断线后需要重新创建 / 加入房间，不提供中途重连。
- 素材来源、授权和 AI 辅助情况见 `MyGame/Docs/第三方与素材.md` 及 `MyGame/Docs/C-AI使用说明.md`。
