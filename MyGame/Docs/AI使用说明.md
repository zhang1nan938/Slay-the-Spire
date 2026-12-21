# AI 辅助开发记录

本次以用户提供的工程 ZIP、课程说明和分工截图为输入，使用 OpenAI Codex 辅助阅读工程、生成并修订下列代码、调试、编写文档与整理答辩材料。此页说明范围，不代替原始对话记录。请将实际使用的 AI 对话另行留存并按课程要求随项目提交，其他成员补充各自记录。

| 位置 | 本次 AI 参与的工作 |
| --- | --- |
| Classes/network/ | 新增 NetworkTransport、CommandCodec、RoomState、BattleSync、CoopBattle。覆盖 TCP、帧处理、数据校验、房间状态和协作战斗。 |
| Classes/battle/Battle.h | 仅增加 net::CoopBattle 的前置声明和友元，允许同步首领字段、应用角色被动。核心规则沿用原件。 |
| Classes/scene/RoomScene.*、Classes/app/SettingsLayer.* | 新增联机界面与音量、全屏设置。 |
| Classes/scene/MainMenuScene.cpp、MapScene.cpp、SceneRouter.*，Classes/ui/UiButton.cpp、Classes/AppDelegate.cpp | 接线、可见性与回调保护、按钮音效及音频生命周期。 |
| Resources/audio/click.wav | 合成短提示音。 |
| tests/TestRunner.h、TransportTest.cpp、CoopBattleTest.cpp、NetworkTest.cpp | 新增测试框架、通信及协作测试。原 BattleTest.cpp、CardEffectTest.cpp 保留。 |
| CMakeLists.txt、scripts/、.gitignore、两级 README 和 D 模块说明 | 配置、构建、打包、验收、答辩和协作说明。 |

## 答辩前要能自己解释

- 为什么房主从连接方向确定客机的身份，为什么不允许客机直接更新生命值。
- 为什么一条 TCP 消息可能拆成多个片段，怎样检查 4 字节长度字段和缓冲区上限。
- 为什么手牌位置必须与快照版本绑定，如何处理拒绝、重复点击和旧请求。
- 两份 Battle 如何共用同一首领的状态，为什么随机敌方效果需要调整当前适配器。
- 如何重现胜负、断线和非法出牌，怎样从实测记录区分同机与异机测试。

原工程的其他作者、素材来源与授权依据以团队记录为准。此次未代组员提交 Git 记录、上传仓库或提交课程平台。
