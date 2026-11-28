# RA2_X

基于 Unreal Engine 5.7 的即时战略游戏原型《红警：中华崛起》。

## 当前状态

- 主菜单与 4 个二级页面已完成
- 红警式操作、右侧指挥栏、多矿脉采矿经济已完成
- 全兵种生产、建筑树、电力/人口、防空/对地、AI 建造树已完成
- 战场快照保存与读档已接通
- 63 张资产图已生成并接入图鉴；正式 3D 美术、单位语音、武器音效与打包发布尚未完成

## 环境要求

- Unreal Engine 5.7.4
- Visual Studio 2022，安装“使用 C++ 的游戏开发”工作负载
- Git LFS

首次拉取后执行：

```powershell
git lfs install
git lfs pull
```

## 打开与运行

1. 打开 `RA2X/RA2X.uproject`
2. 按提示编译 `RA2XEditor` 的 `Development` / `Win64` 目标
3. 启动后默认进入 `LVL_MainMenu`

更完整的构建、调试和截图验证流程见 [构建与调试指南](docs/03-开发指南/构建与调试指南.md)。

## 仓库结构

```text
RA2X/
  Config/      项目配置
  Content/     UE 资产与关卡（Git LFS）
  Source/      C++ 源码
  RA2X.uproject
docs/          产品、技术、开发和美术文档
tools/         辅助脚本
```

`Intermediate/`、`Saved/`、`Binaries/`、`DerivedDataCache/` 和 IDE 本地文件不会提交。

## 文档入口

[文档总索引](docs/README.md)

## 资产说明

UE 资产、关卡、音频和图片通过 Git LFS 管理。克隆仓库前请先安装 Git LFS，否则只会得到指针文件。
