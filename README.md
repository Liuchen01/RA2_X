# RA2_X

基于 **Unity 6 LTS** 的即时战略游戏原型《红警：中华崛起》。

## 当前状态

- 项目处于**设计定型阶段**：设计文档已完成并补全全部数值（v1.1），Unity 工程尚未创建
- 设计已完成：三阵营编制与数值、单位属性基线、通用资产数值、经济与对局规则、矿脉与中立机制、菜单与 HUD 交互、红警式鼠标操作
- 待实现：Unity 工程骨架、菜单系统、战斗玩法、AI、存档、美术与音频
- 早期 Unreal Engine 5 原型已废弃，不再维护

## 环境要求

- Unity 6 LTS（6000.0.x），安装 Windows Build Support (IL2CPP)
- Visual Studio 2022 或 Rider，安装 Unity 开发工作负载
- Git LFS（用于场景、模型、音频、图片等二进制资产）

首次拉取后执行：

```powershell
git lfs install
git lfs pull
```

## 打开与运行

1. 用 Unity Hub 打开工程根目录（`RA2XUnity/`，工程创建后生效）
2. 首次打开等待 Package 导入与脚本编译完成
3. 打开 `Assets/Scenes/MainMenu.unity` 后按 Play，或执行菜单 `RA2X → Build → Windows`

更完整的构建、调试与验收流程见 [构建与调试指南](docs/03-开发指南/构建与调试指南.md)。

## 仓库结构

```text
RA2XUnity/            Unity 工程（待创建）
  Assets/
    Scenes/           主菜单 / 战斗场景
    Scripts/          玩法、UI、数据、存档
    Data/             ScriptableObject 资产表
    Art/              美术资源
    Audio/            音频资源
  Packages/
  ProjectSettings/
docs/                 产品、技术、开发、资产文档
logs/                 全部日志统一存放（内容不入库，保留 README）
tools/                辅助脚本（待创建）
Screenshots/          验收截图输出（自动创建，不入库）
```

`Library/`、`Temp/`、`Obj/`、`UserSettings/`、`Builds/`、`logs/`、`Screenshots/` 和 IDE 本地文件不会提交。

构建、编译、资产生成等命令产生的日志统一写入 `logs/`，命名约定见 [logs/README.md](logs/README.md)。

## 文档入口

[文档总索引](docs/README.md)

- [游戏设计概要](docs/01-产品与设计/游戏设计概要.md) —— 全部数值的唯一权威源
- [技术架构与工程结构](docs/02-技术架构/技术架构与工程结构.md)
- [战斗原型与联调](docs/02-技术架构/战斗原型与联调.md)
- [编码规范](docs/03-开发指南/编码规范.md)
- [资产清单](docs/04-资产与美术/资产清单.md)

## 资产说明

场景、模型、音频与图片通过 Git LFS 管理。克隆仓库前请先安装 Git LFS，否则只会得到指针文件。
