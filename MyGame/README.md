# MyGame 开发、联机和交付

**局域网联调**　双方使用同一次编译的完整运行包。主菜单点击「联机对战」。有存档时此项排在「继续游戏」「新游戏」之后。同机双开可直接用 127.0.0.1，两台电脑须由队友输入房主的局域网 IPv4。双方都准备后由房主开战。详见 [双机操作说明](Docs/双机联调.txt)。

## 先确定使用场景

| 目的 | 操作 |
| --- | --- |
| 两人试玩 | 只分发 Windows 运行包。各自解压整个目录，双击 MyGame.exe，选择「联机对战」。 |
| 同机预演 | 同一份程序开两次，房主创建，第二个窗口保留 127.0.0.1 直接加入。不要长期最小化。 |
| 从源码构建 | 在包含 CMakeLists.txt 的 MyGame 目录执行下列 PowerShell 命令。 |
| 看协议或答辩 | 从 Docs/D联机设计.md、Docs/Content.md 和 Docs/D答辩讲稿.md 开始。 |

## 构建环境

本次验证为 Windows 11、Visual Studio Community 2022、MSVC 19.43（v143）、Windows SDK 10.0.22621.0、CMake 3.30.5、C++14、Win32 Release。请在 VS Installer 勾选「使用 C++ 的桌面开发」、x86/x64 MSVC、Windows SDK 和「用于 Windows 的 C++ CMake 工具」。脚本另兼容 VS 2026 的生成器名称，本次未在 2026 上复测。完整图形工程使用引擎自带的 **32 位** 依赖，不选 x64。旧版 Win32 SDK 的路径较长，建议工作目录为短英文路径，例如 D:\Spire\MyGame。

统一使用 [Cocos2d-x 3.17.2 官方 ZIP](https://digitalocean.cocos2d-x.org/Cocos2D-X/cocos2d-x-3.17.2.zip)，含 RapidJSON 1.1.0。官方包的 SHA-256 为 `621D8C526C3AEF71AF7C024C61CE320040CF0FA0D79C30743B6947B461C2C407`。引擎、VS 缓存、生成文件和运行包不进版本库。WinSock 2 由系统 SDK 提供。

## 构建与启动

在 MyGame 打开 PowerShell。首次可一键获取引擎、生成工程、编译、测试并启动，关闭游戏后脚本才退出。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -SetupEngine -Run
```

已有引擎可直接传根目录，须能找到 cocos/cocos2d.h 和 external/json/document.h。已有官方压缩包时，下面第一条解压到项目的 cocos2d 目录，第二条使用默认目录构建。最后一条是引擎已解压到外部时的替代命令。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\setup-engine.ps1 -ArchivePath 'D:\Downloads\cocos2d-x-3.17.2.zip'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -EngineRoot 'D:\SDK\cocos2d-x-3.17.2' -Run
```

下载中断时脚本会尝试续传。若校验不符，请保留报错并重新获取正确版本。没有管理员权限也可以使用独立可写目录。工程不依赖某一位同学的硬盘路径。路径过长时将仓库放到短路径，引擎和构建目录也可分别传 `-EngineRoot` 和 `-BuildDir`。生成器或平台变化时使用新构建目录。

如已在开发者 PowerShell 的 PATH 中配置 CMake，且 SDK 放在 MyGame/cocos2d，也可手动执行：

```powershell
cmake -S . -B build-local -G "Visual Studio 17 2022" -A Win32
cmake --build build-local --config Release --parallel 2
ctest --test-dir build-local -C Release --output-on-failure
.\build-local\bin\MyGame\Release\MyGame.exe
```

CMake 4 配置旧引擎时加 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`。VS 可打开生成的 MyGame.sln 或 .slnx，选择 MyGame、Release、Win32。Debug 用于开发机调试，分发使用 Release。运行时保留整个 Resources 目录及依赖。CMake 从 SDK 自动带上音频库需要的 x86 msvcr110.dll。

## 独立测试与打包

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -TestsOnly -BuildDir build-tests
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\package.ps1
```

第一条只编译控制台测试，复用 SDK 的 JSON 头，不构建 Cocos 图形引擎。纯 CMake 下还可用 `-DD_TESTS_ONLY=ON -DRAPIDJSON_DIR=包含document.h的目录`。第二条需要完成完整 Release 构建，从 build-local 生成 MyGame-Win32.zip。外部 SDK 或构建目录须给两脚本传同样的 `-EngineRoot`、`-BuildDir`。已有同名 ZIP 时使用 `-OutFile` 指定新文件。若 VS 的 Redist 目录未自动识别，给打包脚本传 `-CrtDir` 指向 x86 的 Microsoft.VC143.CRT 文件夹。

打包脚本按当前 Win32 导入库与实际使用的字体、图片、音效选择文件。全组合入新资源或库后同步扩充 scripts/package.ps1，重新解压并独立启动验证。不直接复制单个 EXE。

## 联机操作

1. 同一局域网中，房主点「创建房间」，将 `ipconfig` 中对应活动网卡的 IPv4 告知队友。队友点 IP 框输入数字和点，按退格可删一位，Delete 清空，点「加入房间」。端口固定 TCP 9527。只在可信专用网络放行此程序，勿关闭防火墙。
2. 分别选择奶龙或宿傩（可相同或不同），双方准备。更换角色先取消准备，只有房主能开战。
3. 开始后先进入和单机一致的路线地图：房主滚轮查看并点击金色节点前进，普通战斗、精英战斗、休息处和宝箱依次同步；宝箱只能获得普通遗物，卡牌奖励各自选择自己的角色牌池。
4. 战斗使用单机真实敌人与多敌人意图，每个玩家拥有独立手牌、能量、牌组、生命和护盾；当前行动者点击卡牌，需要目标的牌再点击敌人。房主结束后轮到队友，队友结束后敌方行动。击败普通/精英敌人后进入卡牌奖励，击败最终首领则共同通关；任一玩家倒下则远征失败。
5. 连不上时先同机双开，然后核对版本、IPv4、专用网络权限和网络隔离。校园网若隔离客户端，可改用同一手机热点。只开一个房主窗口。

## 已知范围

当前 CMake 编入 Classes/battle 与 Classes/content。Classes/data、Classes/model 和 MyGame 根目录的旧副本保留，尚未编入此战斗链路。主菜单「开始游戏」进入单机地图，完整单机选角、战斗、奖励、首领和最终结算须由团队继续集成。当前战斗引擎直接清空中毒，未实现中毒伤害。联机使用奶龙/宿傩并推进同步地图与奖励。详见 Docs/D验收记录.md。
