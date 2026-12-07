# MyGame 基础示例

引擎：Cocos2d-x 3.17.2。已在一台 Windows 电脑上使用 Visual Studio Community 2026、MSVC v145、Windows SDK 10.0.26100.0 编译 Debug Win32 成功。

## 配置引擎

从官方历史下载站获取 https://digitalocean.cocos2d-x.org/Cocos2D-X/cocos2d-x-3.17.2.zip 。

解压后，建立本目录下的 `cocos2d` 文件夹，将压缩包中 `cocos2d-x-3.17.2` 文件夹的内容复制进去。最终必须存在 `MyGame/cocos2d/cocos/CMakeLists.txt`，不能多套一层文件夹。保留引擎及其第三方依赖的原始许可文件。

引擎未包含在此上传包中，四台电脑必须获取同一版本的完整官方压缩包。

## Windows 构建

在 Visual Studio 的开发人员命令提示符中，进入 MyGame 目录执行：

```bat
cmake -S . -B build-local -G "Visual Studio 18 2026" -A Win32 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build-local --config Debug --target MyGame -- /m:1 /nr:false
```

VS 2022 用户需使用对应的生成器 `Visual Studio 17 2022`；该组合尚未在本项目中验证。各电脑生成自己的 build-local，不上传生成结果。

打开生成的 MyGame.slnx（或 MyGame.sln），选择 MyGame 为启动项目、Debug/Win32，按 F5。也可从 build-local/bin/MyGame/Debug 运行 MyGame.exe。

## 当前内容与来源

- Classes/AppDelegate 和 HelloWorldScene，以及 Resources 等为官方模板代码，保留原始许可。

协作时从团队最新主分支创建功能分支，小步提交、检查测试后合并。每位成员使用自己的 Git 身份提交。

本包仅包含官方默认样例及构建配置，不含团队卡牌功能和测试。CMakeLists.txt 仅增加默认启动项目设置。
