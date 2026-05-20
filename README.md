# Windows VM Control Tool

一个用于个人 Windows 虚拟机环境的小工具。当前包含两个版本：

- C++ Win32 图形界面版：`WindowsUpdateTool.sln`
- PowerShell 菜单版：`WindowsUpdateTool.ps1`

## C++ 图形界面版

- 一键关闭 Windows Update
- 恢复 Windows Update
- 查看当前服务和策略状态
- 在界面中显示当前是否关闭 Windows 系统更新
- 手动关闭或启用 Windows Defender
- 查看 Windows Defender 服务和策略状态
- 清理常见系统垃圾和缓存文件
- 中文/英文界面切换
- 自绘 Win32 界面，无 MFC、Qt、ImGui 依赖

### 使用方法

1. 用 Visual Studio 2019 打开 `WindowsUpdateTool.sln`
2. 选择 `Release | x64`
3. 生成解决方案
4. 右键生成出的程序，选择“以管理员身份运行”

已验证的生成输出位置：

```text
bin\Win32\Release\WindowsUpdateToolGui.exe
bin\x64\Release\WindowsUpdateToolGui.exe
```

图形界面版会直接调用 Windows 服务控制管理器和注册表 API，不依赖 PowerShell。

### Windows 7 SP1 说明

项目已按 Windows 7 兼容方式构建：

- 链接子系统最低版本为 `6.01`
- Release 版本使用静态运行库 `/MT`
- 提供 32 位和 64 位程序

如果你的 Windows 7 SP1 是 32 位系统，请运行：

```text
bin\Win32\Release\WindowsUpdateToolGui.exe
```

如果你的 Windows 7 SP1 是 64 位系统，请运行：

```text
bin\x64\Release\WindowsUpdateToolGui.exe
```

Windows 7 没有 `UsoSvc` 和 `WaaSMedicSvc` 时，状态里显示服务不存在是正常现象。

Windows 7 的 Defender 核心服务通常是 `WinDefend`；如果系统安装了 Microsoft Security Essentials 或 Defender 组件不存在，工具会在日志中提示服务不存在。

## PowerShell 版

1. 右键 `Run-WindowsUpdateTool.bat`
2. 选择“以管理员身份运行”
3. 按菜单选择需要的操作

## 操作说明

关闭 Windows Update 会尝试：

- 停止并禁用 Windows Update 相关服务
- 写入本地策略注册表项 `NoAutoUpdate=1`
- 写入本地暂停更新设置
- 如果 `WaaSMedicSvc` 通过普通服务 API 禁用失败，会尝试对该服务注册表项执行高级 ACL 兜底并写入 `Start=4`

恢复 Windows Update 会尝试：

- 恢复服务启动类型
- 删除本工具写入的本地更新策略和暂停项
- 启动 `bits` 和 `wuauserv`
- 如果 `WaaSMedicSvc` 曾被高级兜底处理，会尝试写回 `Start=3`

关闭 Windows Defender 会尝试：

- 写入 `HKLM\SOFTWARE\Policies\Microsoft\Windows Defender`
- 设置 `DisableAntiSpyware=1`
- 设置 `DisableAntiVirus=1`
- 写入实时防护策略 `DisableRealtimeMonitoring=1`
- 停止并禁用 `WinDefend` 服务

启用 Windows Defender 会尝试：

- 删除本工具写入的 Defender 本地策略项
- 恢复 `WinDefend` 服务为自动启动
- 启动 `WinDefend` 服务

垃圾清理会尝试清理：

- 当前用户临时目录
- `Windows\Temp`
- `Windows\SoftwareDistribution\Download`
- 系统 Internet Cache 目录
- 回收站

清理时只删除目标目录下的内容，不删除目录本身；重解析点、被占用文件和受保护文件会跳过，并在日志里显示统计信息。

建议只在自己的虚拟机或测试环境里使用。操作后如果 Windows 设置界面状态没有立刻刷新，请重启虚拟机。
