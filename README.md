# 双人远征：联机卡组构筑冒险

<<<<<<< Updated upstream
**局域网联调**　双方使用同一次编译的完整运行包。主菜单点击「联机对战」。有存档时此项排在「继续游戏」「新游戏」之后。同机双开可直接用 127.0.0.1，两台电脑须由队友输入房主的局域网 IPv4。双方都准备后由房主开战。详见 [双机操作说明](MyGame/Docs/双机联调.txt)。

程序设计范式课程项目，成员 D 联调版。Windows 10 / 11，Visual Studio 2022，C++14，Cocos2d-x **3.17.2**，Win32。当前版本以 `MyGame/CMakeLists.txt` 和 `MyGame/Classes` 为准。

**只想试玩**：完整解压 Windows 运行包，双击 MyGame.exe，选「联机对战」。一人创建房间，另一人在同一局域网输入房主 IPv4 加入。选角、双方准备、房主开始。详见[双机联调步骤](MyGame/Docs/双机联调.txt)。
=======
程序设计范式课程项目。当前工程以 `MyGame/CMakeLists.txt`、`MyGame/Classes/battle`、`MyGame/Classes/content` 和 `MyGame/Classes/network` 为准。

## 开发环境
>>>>>>> Stashed changes

- 操作系统：Windows 10/11
- IDE：Visual Studio Community 2022
- MSVC：v143，C++14
- Windows SDK：10.0.22621.0 或更高版本
- CMake：3.30.5（Visual Studio 自带 CMake 工具也可以）
- 目标平台：Win32（x86）
- 游戏引擎：Cocos2d-x 3.17.2
- 网络：Windows WinSock 2，TCP
- 联机端口：`9527`

在 Visual Studio Installer 中勾选“使用 C++ 的桌面开发”、MSVC x86/x64、Windows SDK 和“用于 Windows 的 C++ CMake 工具”。建议把仓库放在较短的英文路径，例如 `C:\Spire\Slay-the-Spire`。

## 依赖

项目需要完整的 Cocos2d-x 3.17.2 SDK。SDK 中同时包含项目使用的 RapidJSON 头文件。引擎目录应满足：

```text
MyGame/cocos2d/cocos/CMakeLists.txt
MyGame/cocos2d/cocos/cocos2d.h
MyGame/cocos2d/external/json/document.h
```

仓库不会提交引擎、生成目录、Visual Studio 缓存或运行包。

## 构建与启动

打开 PowerShell，进入 `MyGame` 目录：

```powershell
cd "C:\Users\<你的用户名>\source\repos\Slay-the-Spire\MyGame"
```

首次构建、自动下载并校验 Cocos2d-x 3.17.2，同时编译、测试并启动：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -SetupEngine -Run
```

引擎已经放在 `MyGame/cocos2d` 时：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

指定外部引擎目录时：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 `
    -EngineRoot 'D:\SDK\cocos2d-x-3.17.2' -Run
```

只编译并运行控制台测试：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 `
    -TestsOnly -BuildDir build-tests
```

也可以手动使用 CMake：

```powershell
cmake -S . -B build-local -G "Visual Studio 17 2022" -A Win32
cmake --build build-local --config Release --parallel 2
ctest --test-dir build-local -C Release --output-on-failure
```

构建成功后，游戏位于：

```text
MyGame/build-local/bin/MyGame/Release/MyGame.exe
```

运行包必须完整解压，不能只复制 `MyGame.exe`；`Resources`、运行库 DLL 和可执行文件必须保持完整目录结构。

## 单机操作

1. 启动程序，选择“开始游戏”。
2. 在战斗界面点击手牌出牌。
3. 需要目标的攻击牌会作用于当前可选敌人。
4. 点击“结束回合”，敌人执行意图后进入下一回合。
5. 战斗日志用于查看伤害、格挡和回合变化。
6. 使用 `Esc` 或界面中的返回按钮退出当前界面。

当前版本的完整单机地图、奖励、首领和最终结算流程仍需团队继续联合验收；联机模式是当前可重点演示的完整流程。

## 选题三：联机准备步骤

### 同一台电脑测试

1. 双击 `MyGame.exe` 两次，打开两个游戏窗口。
2. 两个窗口都选择“联机合作”。
3. 第一个窗口点击“创建房间”。
4. 第二个窗口在房主 IPv4 输入框保留 `127.0.0.1`，点击“加入房间”。
5. 双方选择角色并点击“准备就绪”。
6. 房主点击“开始合作战斗”。

### 两台电脑局域网测试

1. 两台电脑使用同一个可信的 Wi-Fi、以太网或手机热点。
2. 房主点击“创建房间”。
3. 房主执行：

   ```powershell
   ipconfig
   ```

4. 找到正在使用的 Wi-Fi 或以太网适配器下的 `IPv4 Address`，例如 `192.168.1.23`，把这个地址告诉队友。
5. 队友在“房主 IPv4”输入框填写该地址，点击“加入房间”。端口固定为 TCP `9527`，不需要手动填写端口号。
6. 双方选择角色并准备，房主点击“开始合作战斗”。

### 防火墙和故障排查

- 第一次创建房间时，只在可信的“专用网络”允许本程序通过 Windows 防火墙。
- `127.0.0.1` 只适用于同机双开，不能发给另一台电脑。
- 不要把默认网关、VPN 地址或虚拟网卡地址当作房主 IP。
- 校园网如果隔离设备，可改用两台电脑都连接的手机热点。
- 不要关闭系统防火墙，也不要把端口映射到公网。
- 连接失败时确认双方版本相同，再检查 IPv4、TCP `9527` 和网络权限。
- 当前版本不支持断线续局；断线后双方离开房间并重新创建/加入。

## 联机操作

- 房主先行动，队友随后行动，最后由首领攻击双方。
- 点击手牌出牌；攻击牌默认选择当前首领，防御牌作用于自己。
- 双方分别拥有自己的手牌、生命、能量和格挡。
- 点击“结束回合”交出行动权。
- 首领生命归零时双方共同胜利；任一玩家倒下时双方共同失败。

## 打包运行文件

完成 Release 构建后，在 `MyGame` 目录执行：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\package.ps1
```

脚本会生成 `MyGame-Win32.zip`。分发时使用整个压缩包，不要单独发送 EXE 或 DLL。

## 其他文档

- [MyGame 开发、测试和打包说明](MyGame/README.md)
- [双机联调步骤](MyGame/Docs/双机联调.txt)
- [联机设计说明](MyGame/Docs/D联机设计.md)
- [当前内容与规则](MyGame/Docs/Content.md)
- [第三方与素材说明](MyGame/Docs/第三方与素材.md)
