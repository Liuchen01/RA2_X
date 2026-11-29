# logs/

项目全部日志的**统一存放目录**。今后任何构建、运行、验收产生的日志都写到这里，不再散落在仓库根目录。

## 命名约定

| 日志类型 | 文件名 | 产生方式 |
|---|---|---|
| 命令行构建 | `build_<用途>.log` | `Unity.exe -logFile logs/build_xxx.log` |
| 资产生成 | `gen_data.log` | `-executeMethod ...DataGenerator.GenerateAll` |
| 场景生成 | `gen_scenes.log` | `-executeMethod ...SceneGenerator.GenerateScenes` |
| 工程设置 | `setup.log` | `-executeMethod ...ProjectSetup.Apply` |
| 编译检查 | `compile.log` | `-batchmode -quit`（仅编译不打包） |
| 玩家运行日志 | `player.log` | 从 `%USERPROFILE%\AppData\LocalLow\RA2X\RA2X\Player.log` 复制 |

命名统一用**小写 + 下划线**，不使用中文与空格，避免命令行与脚本处理时的编码问题。

## 标准命令

```powershell
$unity = "E:\Tuanjie\Editor\2022.3.62f3c1\Editor\Unity.exe"
$logs  = "E:\RA2_X\logs"

# 编译检查
& $unity -batchmode -quit -nographics -projectPath "E:\RA2_X\RA2XUnity" `
  -logFile "$logs\compile.log"

# 打包
& $unity -batchmode -quit -nographics -projectPath "E:\RA2_X\RA2XUnity" `
  -executeMethod RA2X.Bootstrap.Editor.SceneGenerator.BuildWindows `
  -logFile "$logs\build_windows.log"

# 复制玩家运行日志
Copy-Item "$env:USERPROFILE\AppData\LocalLow\RA2X\RA2X\Player.log" "$logs\player.log" -Force
```

## 版本控制

`logs/` **不进版本库**（`.gitignore` 已忽略 `*.log`）。本 README 是唯一例外，用于说明目录用途。

日志是本地排查产物，包含完整路径与机器信息，不应提交。

## 排查入口

日志体积可能很大（单次打包 200 KB 以上），优先搜索而不是整篇阅读：

```powershell
# 只看错误
Select-String -Path "E:\RA2_X\logs\build_windows.log" -Pattern "error CS|BuildFailed"

# 看构建结果
Select-String -Path "E:\RA2_X\logs\build_windows.log" -Pattern "\[Build\]"
```

Unity 自身的编辑器日志仍在 `%LOCALAPPDATA%\Unity\Editor\Editor.log`（团结引擎为对应目录），不在此目录内。
