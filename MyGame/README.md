# MyGame 开发、构建、联机与交付说明

本项目最终版本包含完整的**单机流程**和**双人联机流程**。主菜单提供「开始游戏 / 继续游戏 / 联机对战」等入口；单机包含奶龙、两面宿傩两名角色以及 16 层多路线地图、普通/精英/Boss 战斗、卡牌奖励、遗物、休息处、宝箱、牌组、图鉴和存档；联机支持同步地图推进、敌人战斗、卡牌奖励和最终 Boss。

**局域网联调**　双方使用同一次编译的完整运行包。主菜单点击「联机对战」。有存档时此项排在「继续游戏」「新游戏」之后。同机双开可直接用 `127.0.0.1`，两台电脑须由队友输入房主的局域网 IPv4。双方都准备后由房主开战。详见 [双机操作说明](Docs/双机联调.txt)。

## 先确定使用场景

| 目的 | 操作 |
| --- | --- |
| 单机试玩 | 解压运行包，双击 `MyGame.exe`，选择「开始游戏」或「继续游戏」。 |
| 两人试玩 | 只分发 Windows 运行包。各自解压整个目录，双击 `MyGame.exe`，选择「联机对战」。 |
| 同机预演 | 同一份程序开两次，房主创建，第二个窗口保留 `127.0.0.1` 直接加入。不要长期最小化。 |
| 从源码构建 | 在包含 `CMakeLists.txt` 的 `MyGame` 目录执行下列 PowerShell 命令。 |
| 看协议或答辩 | 从 `Docs/D联机设计.md`、`Docs/Content.md`、`Docs/D答辩讲稿.md` 和 C 部分 AI 文档开始。 |

## 构建环境

- Windows 10 / 11，Win32（x86）；
- Visual Studio 2022 / 2026（按本机安装选择 CMake 生成器）；
- C++14，Windows SDK；
- Cocos2d-x 3.17.2，使用官方 SDK 的 RapidJSON；
- CMake 3.30 或更高版本；CMake 4 配置旧引擎时加 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`。

在 Visual Studio Installer 中勾选「使用 C++ 的桌面开发」、x86/x64 MSVC、Windows SDK 和「用于 Windows 的 C++ CMake 工具」。完整图形工程使用 Cocos 引擎自带的 **32 位**依赖，不要选 x64。旧版 Win32 SDK 的路径较长，建议工作目录使用短英文路径。

统一使用 [Cocos2d-x 3.17.2 官方 ZIP](https://digitalocean.cocos2d-x.org/Cocos2D-X/cocos2d-x-3.17.2.zip)，含 RapidJSON 1.1.0。官方包的 SHA-256 为 `621D8C526C3AEF71AF7C024C61CE320040CF0FA0D79C30743B6947B461C2C407`。引擎、VS 缓存、生成文件和运行包不放进源码仓库；分发时使用完整的 Win32 运行包。WinSock 2 由系统 SDK 提供。

## 从源码构建与启动

在 `MyGame` 打开 PowerShell。首次可一键获取引擎、生成工程、编译、测试并启动，关闭游戏后脚本才退出。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -SetupEngine -Run
```

已有引擎可直接传根目录，须能找到 `cocos/cocos2d.h` 和 `external/json/document.h`。已有官方压缩包时，下面第一条解压到项目的 `cocos2d` 目录，第二条使用默认目录构建。最后一条是引擎已解压到外部时的替代命令。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup-engine.ps1 -ArchivePath 'D:\Downloads\cocos2d-x-3.17.2.zip'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -EngineRoot 'D:\SDK\cocos2d-x-3.17.2' -Run
```

当前课程提交使用 Visual Studio 2026 的 Win32 工具链验证，脚本同时兼容 Visual Studio 2022 的生成器名称。下载中断时脚本会尝试续传；缓存校验失败时请重新获取对应版本。没有管理员权限时也可以使用可写的独立目录。

如已在开发者 PowerShell 的 PATH 中配置 CMake，且 SDK 放在 `MyGame/cocos2d`，也可手动执行：

```powershell
cmake -S . -B build-local -G "Visual Studio 17 2022" -A Win32
cmake --build build-local --config Release --parallel 2
ctest --test-dir build-local -C Release --output-on-failure
.\build-local\bin\MyGame\Release\MyGame.exe
```

使用 Visual Studio 2026 时，将生成器换成对应的 2026 生成器。可执行文件位于 `build-local/bin/MyGame/Release/MyGame.exe`。运行时保留整个 `Resources` 目录和所需 DLL；`Debug` 用于开发机调试，分发使用 `Release`。CMake 会从引擎 SDK 自动带上音频库需要的 x86 `msvcr110.dll`。

## 单机操作

1. 启动程序，选择「开始游戏」；有存档时也可以选择「继续游戏」。
2. 选择奶龙或两面宿傩，进入 16 层多路线地图。
3. 地图会随机显示普通战斗、精英战斗、休息处、宝箱和最终 Boss 节点；滚轮可查看整张地图。
4. 点击可达的金色节点前进；进入战斗后点击手牌出牌，需要目标的攻击牌再选择敌人。
5. 击败敌人后选择卡牌奖励；休息处可升级卡牌；宝箱可获得遗物。
6. 每张牌只能升级一次，升级后的卡面会切换到预渲染的升级卡面。
7. 通过「菜单」返回主菜单或退出游戏；退出前已完成的战斗和地图进度会保存。

存档位置为 `%LOCALAPPDATA%\MyGame\run_save.txt`（由 Cocos 的 `FileUtils::getWritablePath()` 决定）。每场战斗开始时记录快照；失败后选择「再试一次」或中途退出后再继续，会回到该场战斗开始前的状态，并保持同一批敌人。

## 联机操作

1. 双方启动同一版本的运行包，主菜单选择「联机对战」。
2. 同一局域网中，房主点「创建房间」，将 `ipconfig` 中对应活动网卡的 IPv4 告知队友。队友点 IP 框输入数字和点，按退格可删一位，Delete 清空，点「加入房间」。端口固定 TCP `9527`。只在可信专用网络放行此程序，勿关闭防火墙。
3. 分别选择奶龙或宿傩（可相同或不同），双方准备。更换角色先取消准备，只有房主能开战。
4. 开始后先进入和单机一致的路线地图：房主滚轮查看并点击金色节点前进，普通战斗、精英战斗、休息处和宝箱依次同步；宝箱只能获得普通遗物，卡牌奖励各自选择自己的角色牌池。
5. 战斗使用单机真实敌人与多敌人意图，每个玩家拥有独立手牌、能量、牌组、生命和护盾；当前行动者点击卡牌，需要目标的牌再点击敌人。房主结束后轮到队友，队友结束后敌方行动。击败普通/精英敌人后进入卡牌奖励，击败最终首领则共同通关；任一玩家倒下则远征失败。
6. 连不上时先同机双开，然后核对版本、IPv4、专用网络权限和网络隔离。校园网若隔离客户端，可改用同一手机热点。只开一个房主窗口。

当前版本不支持断线续局；掉线后双方离开房间并重新创建/加入。

## 独立测试与打包

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -TestsOnly -BuildDir build-tests
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\package.ps1
```

第一条只编译控制台测试，复用 SDK 的 JSON 头，不构建 Cocos 图形引擎。纯 CMake 下还可用 `-DD_TESTS_ONLY=ON -DRAPIDJSON_DIR=包含document.h的目录`。第二条需要完成完整 Release 构建，从 `build-local` 生成 `MyGame-Win32.zip`。外部 SDK 或构建目录须给两脚本传同样的 `-EngineRoot`、`-BuildDir`。已有同名 ZIP 时使用 `-OutFile` 指定新文件。

当前课程交付的运行包使用完整目录打包：必须保留 `MyGame.exe`、所有 DLL、`Resources` 和说明文档。不要直接复制单个 EXE。

## 主要内容与范围

- CMake 编译 `Classes/battle`、`Classes/content`、`Classes/network`、`Classes/scene`、`Classes/app` 和 `Classes/ui` 的当前代码；
- `Classes/data`、`Classes/model` 和根目录旧副本不作为当前功能链路的主实现，具体以 `CMakeLists.txt` 编入的源文件为准；
- 当前敌人机制以队友合入的 `Classes/content/EntityDatabase.h` 为准；C 侧图片映射在 `Classes/scene/CharacterPresets.h`，不自行改写队友的敌人定义；
- 联机奖励、地图推进、角色和 Boss 流程以队友最新的 `feat/content-b` / `main` 合入版本为准；
- 详细的当前规则见 [Content.md](Docs/Content.md)、[D联机设计.md](Docs/D联机设计.md)、[D验收记录.md](Docs/D验收记录.md) 和 [Battle-UI.md](Docs/Battle-UI.md)。

## 文档与 AI 使用记录

- [双机联调步骤](Docs/双机联调.txt)
- [当前内容与规则](Docs/Content.md)
- [联机设计说明](Docs/D联机设计.md)
- [联机验收记录](Docs/D验收记录.md)
- [战斗 UI 说明](Docs/Battle-UI.md)
- [敌人素材映射](Docs/Enemy-Art.md)
- [第三方与素材说明](Docs/第三方与素材.md)
- [C 部分 AI 使用说明](Docs/C-AI使用说明.md)
- [C 部分 AI 对话记录](Docs/C-AI对话记录-整理版.md)
- [C 部分 AI 需求实现整理稿](Docs/C-AI需求实现整理稿.md)
- [C 部分 AI 答辩问答](Docs/C-AI答辩问答.md)
