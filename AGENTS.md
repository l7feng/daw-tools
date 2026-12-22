# AGENTS.md — DAW Tools 协作与发版约定

本文件给后续接手的人/Agent 使用，只写现状与硬约束；面向使用者的口径见 [`README.md`](README.md)。

Windows 原生 DAW 开发版：C++20 + JUCE（锁定提交）+ Tracktion Engine 3.2.0，CMake + Ninja 构建，界面为自绘 Win32/Direct2D 工作台。当前版本 `0.2.0`（Pro Tools 借鉴首批，标签 `v0.2.0`），仍是开发增量，完整 DAW 未完成。

## 目录职责

- `src/`：C++ 源码——`workbench.cpp`（JUCE 应用入口、版本号 `getApplicationVersion()`、GUI 与命令分发）、`editor.hpp`（时间线与编辑；Pro Tools 借鉴首批起内含 `CommandSpec` 命令注册表、`TimeRange`、四编辑模式与工具栏接线）、`edit_policy.hpp`（编辑决策纯函数，无窗口依赖：网格/吸附换算、Shuffle 拖拽与删除规划、Spot 起点解析、Smart Tool 三区命中、Tab 边界跳转）、`version.hpp`（版本单一来源 `kAppVersion`，由 CMake 编译宏 `DAWTOOLS_VERSION` 注入）、`session.hpp`（工程与轨道；含 `heal` 复原切分、`clipBoundaries`、`applyShuffle`/`removeWithRipple`）、`plugin_chain.hpp` / `plugin_panel.hpp` / `plugin_scan.hpp`（VST3 链与隔离扫描）、`stem_job.hpp` / `export_job.hpp`（分轨与导出）、`render_guard.hpp` / `input_watch.hpp` / `staging_copy.hpp`（渲染保护与提交）、`platform_probe.cpp`（设备探针）、`i18n.hpp`。
- `tests/`：C++ 离线用例头文件（`offline_cases.hpp`、`editor_cases.hpp`、`mixer_cases.hpp`、`export_cases.hpp`、`edit_policy_cases.hpp`（命令注册表与编辑纯函数/Shuffle/Spot/Smart 区域/边界/heal，挂 `--self-test`，写 `edit-policy-result.json`）、`freeze_*`、`stem_*`、`pdc_*`、`plugin_*` 等）、确定性测试插件（`gain_fixture.cpp`、`delay_fixture.cpp`、`scan_fault_fixture.cpp`）、`isolated_main.cpp`、`backend/`（后端与设备验证程序）、`test_scan_supervisor.py`（扫描监督程序故障注入）。
- `scripts/`：唯一运行入口目录——`build-platform.cmd`、`build-engine.cmd`、`build-editor.cmd`、`build-verified.cmd`、`build-backend.cmd`、`build-workbench.cmd`、`build-midi.cmd`、`env-msvc.cmd`（定位本机 VS 2022 工具链）、`run-workbench.py`、`open-gui.py`、`run-backend.py`、`run-device.py`、`run-realtime.py`、`run-midi.py`、`run-validation.py`、`prepare-validation.py`、`scan-plugins.py`、`restore-asio.py` 及 `test-*.py` 验收脚本。
- `assets/`：`brand.png`、`icons/`（`app.png` / `app.ico` / `app.svg`）、`generate_icon.py`。
- `dependencies.lock.json`：第三方依赖的 tag / commit / archive SHA256 / 许可清单，唯一依赖锁定真源。
- `third_party/`：JUCE 与 tracktion_engine 解压后的源码，**`.gitignore` 忽略、不进版本库**，按锁文件散列核对后解压。
- `build/`：CMake 构建目录与验证报告（`build/editor/`、`build/platform/`、`build/native-validation/`），可再生、不手改、不进版本库。
- `Temp/`：一次性产物（`.gitignore` 忽略，只留 `.gitkeep`）。
- 仓库根只放工程配置与文档（`.gitignore`、`CMakeLists.txt`、`dependencies.lock.json`、`README.md`、`CHANGELOG.md`）。

## 命名

- 仓名 `daw-tools`；CMake 工程名 `DawTools`；产品名 `DAW Tools`；发布用 exe `DAW Tools.exe`，验证用独立链接产物 `DAW Tools Verified.exe`；确定性测试插件 `Studio Test Gain`（VST3，`PLUGIN_CODE Stgn`）。
- 主分支 `main`，发版标签 `vX.Y.Z`。
- 版本号不写进目录名与文件名；数据根目录名固定 `D:\Apps\dawtools\`。

## 分支与提交信息

- trunk-based：改动直接提交到 `main`，不长期开分支；一次提交只含一个完整目的，可单独回滚。
- 提交信息 `<type>: <主题>`，主题可用中文或英文；格式化/搬文件不与功能混提。
- 远端为 `origin` → `https://github.com/l7feng/daw-tools.git`。**未获用户授权不 push、不改写历史、不 force push**。

## 开发与运行

- 环境：Visual Studio 2022 C++ 工具链（本机在 D 盘，`scripts/env-msvc.cmd` 负责定位并导出 `VCVARS` / `CMAKE_EXE` / `NINJA_EXE` / `PYTHON_EXE`）、CMake 3.22+、Ninja、Python（`D:\Ai-Files\Tools\BuildEnv\py312\python.exe`，脚本一律用 `-X utf8`）。
- 标准开发循环：
  ```powershell
  .\scripts\build-backend.cmd
  D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/run-backend.py
  .\scripts\build-verified.cmd
  D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/run-workbench.py --editor --verified
  D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/open-gui.py --verified
  ```
- `build-verified.cmd` 复用同一份源码与构建对象，单独链接 `DAW Tools Verified.exe`，避免占用正在运行的默认 exe。
- 开发期默认**不打开音频设备**：回归用离线或 Hosted 软件时钟；真实设备、实时播放、录音与长测都要单独立项验证，不能用离线结果推定。
- `python scripts/scan-plugins.py <插件.vst3> --timeout 20` 做隔离插件扫描，每个候选独立子进程，报告落 `build/native-validation/scan-*`。
- 同机协作：不启动 GUI 抢前台、不结束用户进程、构建用低优先级；必须目视确认的界面项写进回报待办。

## 构建与打包

- C++/CMake 分支：`cmake -S . -B build/platform -G Ninja -DCMAKE_BUILD_TYPE=Release` + `cmake --build build/platform`（或直接 `scripts/build-platform.cmd`），产物 `build/platform/PlatformProbe.exe`。
- 引擎与界面：`scripts/build-editor.cmd`、`scripts/build-verified.cmd` 内部执行 `cmake -S . -B build/editor -G Ninja -DCMAKE_BUILD_TYPE=Release -DSTUDIO_BUILD_ENGINE=ON`，产物 `build/editor/DawTools_artefacts/Release/DAW Tools.exe` 与 `DAW Tools Verified.exe`；确定性 VST3 样本 `build/editor/StudioTestGain_artefacts/Release/VST3/Studio Test Gain.vst3`，不自动复制到系统插件目录。
- 构建目录、`third_party/`、验证报告一律不入库；构建前须已按 `dependencies.lock.json` 核对散列并解压 JUCE 与 tracktion_engine，**不得用其他 JUCE 版本顶替**。
- 交付位置 `D:\Apps\dawtools\app\`：`DAW Tools.exe`、`README.md`、`SHA256SUMS.txt`；运行数据在 `D:\Apps\dawtools\data\`。
- `STUDIO_SOURCE_ROOT` 是编译期源码路径宏（子进程路径校验用），`STUDIO_DATA_ROOT` 是数据根缓存变量（默认 `D:/Apps/dawtools/data`），改数据根要重配 CMake 缓存。

## 版本与发版

- SemVer（`MAJOR.MINOR.PATCH`）：日常开发不动版本号，更新交付版才发版。
- 版本同步点：`CMakeLists.txt` 的 `project(DawTools VERSION …)`（`juce_add_gui_app` 用 `${PROJECT_VERSION}` 跟随，`DAWTOOLS_VERSION` 编译宏与 `src/version.hpp` 的 `kAppVersion` 由它注入）、`src/workbench.cpp::getApplicationVersion()`、`session.hpp` 的 `studioVersion`、界面右下角版本标签（三者均读 `kAppVersion`，不再硬编码）、`CHANGELOG.md`、Windows 文件属性；发版时只改 `project(... VERSION ...)` 一处并同步 `CHANGELOG.md` 与发版说明。
- `CHANGELOG.md` 为表格形态（日期 / 提交 / 说明），最新在上；未提交条目以"未提交"标注。
- 发布顺序：构建 → 离线回归 → 校验产物（退出码、字节数、修改时间、SHA256）→ 备份旧版 → 覆盖 `D:\Apps\dawtools\app\` → 重算 `SHA256SUMS.txt` → 回报。
- 覆盖失败或 exe 被占用时中止并如实回报，不结束用户进程；不提供热更新，改版后须重开窗口。

## 运行数据落点

- 数据根 `D:\Apps\dawtools\data\`（`STUDIO_DATA_ROOT` 缓存变量）：工作区 `workspace\`（由启动参数 `--workspace` 指定）、界面布局 `user-gui-layout.xml`。
- `--workspace` 只接受源码 `build/` 下或数据根下的路径，其他位置直接拒绝。
- 工程目录侧的 `*.assets\freeze\`（按 SHA256 命名的冻结音频）与恢复点资产必须与工程一起保留；移动工程时要一并移动。
- 验证与回归报告落 `build/native-validation/`（可再生、不入库），验收证据与正式数据分开存放。
- 源码仓内不落运行数据；`STUDIO_SOURCE_ROOT` 只用于路径校验，不承载数据。

## 禁止进仓与禁止改动

- 禁止进仓（`.gitignore` 已覆盖）：`/build/`、`/third_party/`、`Temp/*`、`__pycache__/`、`.venv/`、`dist/`、`node_modules/`、`*.log`、`*.bak`、`*.bak-*`、`*_bak-*`。
- 不手改：`build/`、`third_party/`（上游源码，按锁文件解压）、`dependencies.lock.json`（依赖变更时同步更新，不随手改）。
- 不提交第三方插件二进制、真实媒体素材、本机工具链路径。
- 判据：一条路径能否进仓，看它能否由仓库内容与 `dependencies.lock.json` 确定性重建。

## 常用命令

- 平台探针：`.\scripts\build-platform.cmd`，产物 `build/platform/PlatformProbe.exe`（只枚举音频/MIDI 设备，不打开输入输出）。
- 界面构建：`.\scripts\build-editor.cmd`；独立验证链接：`.\scripts\build-verified.cmd`。
- 离线回归：`D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/run-workbench.py --editor --verified`，报告在每次新建的 `build/native-validation/offline-*`。
- 插件 UI 验证：`D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/run-workbench.py --editor --verified --plugin-ui-test`。
- 隔离插件扫描：`python scripts/scan-plugins.py "<插件.vst3>" --timeout 20`；监督程序自测：`python tests/test_scan_supervisor.py`。
- 打开开发界面：`D:\Ai-Files\Tools\BuildEnv\py312\python.exe -X utf8 scripts/open-gui.py --verified`（只用于人工目视，不自动执行）。
- 测试基线（2026-12-22，WORK-I9 / 7FENG，`main@v0.2.0`）：`build/editor` 已全量构建；四条回归 exit 0——离线（`--editor --verified`，edit-policy 215 / editor 31 / mixer 21 / export 3）、`--workspace-ui-test` 119、`--interaction-ui-test` 22（300 轮 2400 次编辑、10 次重开、音频误差 0.0）、`--plugin-ui-test`（`plugin-ui-20261222-225206`，10 项；`StudioScanCrash_VST3` 夹具已单独构建）。`BackendProbe` 目标在 MSVC 14.44 编译 `tracktion_engine` 时触发 C1001 内部编译器错误，尚未构建，不影响主程序与插件 UI 夹具。0.2.0 已同步部署到 7FENG `D:\Apps\dawtools\app\` 与 `D:\Desktop\DAW Tools.lnk`。
- 收尾：清掉 `build/native-validation/` 的一次性报告与临时脚本，仓库内不留构建产物。
