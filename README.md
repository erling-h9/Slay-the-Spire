# 双人远征｜联机卡组构筑冒险

**局域网联调**　双方使用同一次编译的完整运行包。主菜单点击「联机对战」。有存档时此项排在「继续游戏」「新游戏」之后。同机双开可直接用 127.0.0.1，两台电脑须由队友输入房主的局域网 IPv4。双方都准备后由房主开战。详见 [双机操作说明](MyGame/Docs/双机联调.txt)。

程序设计范式课程项目，成员 D 联调版。Windows 10 / 11，Visual Studio 2022，C++14，Cocos2d-x **3.17.2**，Win32。当前版本以 `MyGame/CMakeLists.txt` 和 `MyGame/Classes` 为准。

**只想试玩**：完整解压 Windows 运行包，双击 MyGame.exe，选「联机对战」。一人创建房间，另一人在同一局域网输入房主 IPv4 加入。选角、双方准备、房主开始。详见[双机联调步骤](MyGame/Docs/双机联调.txt)。

**从源码运行**：安装 VS 的「使用 C++ 的桌面开发」、Windows SDK 和 C++ CMake 工具。将工程置于较短的英文目录，进入 MyGame，在 PowerShell 执行下列命令。首次会从官方站点获取并校验约 339 MB 引擎包。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -SetupEngine -Run
```

- [依赖、构建、测试和打包](MyGame/README.md)
- [对象协作、协议、C++ 特性与集成说明](MyGame/Docs/D联机设计.md)
- [实际卡牌、遗物、角色、战斗及胜负规则](MyGame/Docs/Content.md)
- [验收记录与待测项](MyGame/Docs/D验收记录.md)
- [答辩讲稿和常见提问](MyGame/Docs/D答辩讲稿.md)
- [第三方与素材说明](MyGame/Docs/第三方与素材.md)及 [AI 使用范围](MyGame/Docs/AI使用说明.md)

联机已覆盖双人单场合作战斗。单机「开始游戏」保留队友的地图入口，完整单机冒险仍待联合验收。早期 TeamPlan、Architecture 中的引擎版本、角色和示例接口属于设计记录，不能作为已完成功能列表。请保留各成员真实提交，合并后从最终团队版本重新构建。
