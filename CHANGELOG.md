# 变更记录

> 2026-11-09 建立。按时间倒序记录提交；版本号以 `VERSION` 为准，标签以 `git tag` 为准。建立前的逐版说明未单独保留，回溯以 `git log` 为唯一来源。

| 日期 | 提交 | 说明 |
| --- | --- | --- |
| 2026-12-22 | 未提交 | **0.2.0 发版**（Pro Tools 借鉴首批）：版本单一来源——`CMakeLists.txt` `project(DawTools VERSION 0.2.0)`、`juce_add_gui_app(... VERSION ${PROJECT_VERSION})`、新增编译宏 `DAWTOOLS_VERSION` 与 `src/version.hpp`（`kAppVersion`），`workbench.cpp::getApplicationVersion()`、`session.hpp` `studioVersion`、界面右下角版本标签（原硬编码 v0.1.8）统一读它；默认 `DAW Tools.exe` 与 Verified exe 均为 12,862,464 B / FileVersion·ProductVersion 0.2.0 / SHA-256 `c9de2257…`（默认，`e0b5a181…` 为 Verified）；回归 offline-20261222-223909（215/31/21/3）、workspace-223929（119，快照右下角 `DAW 工作站 \| v0.2.0`）、interaction-223930（22）全 exit 0；旧 0.1.9 备份至 `D:\Ai-Files\Tools\Exe\08-DAW Tools（DAW 工作站）\daw-tools-v0.1.9\`，0.2.0 打包至同目录 `daw-tools-v0.2.0\` 并覆盖 `D:\Apps\dawtools\app\`（重算 `SHA256SUMS.txt`）；桌面快捷方式 `DAW Tools.lnk` 已刷新（目标 `D:\Apps\dawtools\app\DAW Tools.exe --workspace D:\Apps\dawtools\data\workspace`）；标签 `v0.2.0` 推送 `origin` |
| 2026-12-22 | `6b4a68e` | T6 收尾（Pro Tools 借鉴首批）：全量回归三条全绿（离线 215 / 工作区 119 / 交互 22）；同步 CHANGELOG、README、AGENTS.md 与 Vault 105/79 文档；未 push、未打 tag、未部署 |
| 2026-12-22 | `570a4e0` | T5 编辑快捷键：`Session::heal` 复原切分（同轨紧邻前段 + 同源 + 源偏移连续才合并，单事务可 undo，离线渲染与两段拼接最大差 <1e-6）、`Session::clipBoundaries`、`Tab`/`Shift+Tab` 片段边界跳转；`Ctrl+E` 切分经注册表与片段菜单（“在光标处切分”显示 Ctrl+E）验证，新增片段菜单“复原切分”（Ctrl+H） |
| 2026-12-22 | `6b32bd4` | T4 Smart Tool 与工具栏扩展：第 4 个工具按钮「智能」（F6+F7 / F7+F8 / Ctrl+7），片段上/中/下三区命中（上 1/3 选择、中 1/3 抓取、下 1/3 左右 8 px 修整、其余抓取；空白区回退选择），鼠标指针随区域变化；`Esc` 未拖拽时循环工具、`'` 循环编辑模式；`resized()` 按 4 按钮重算 |
| 2026-12-22 | `4b3a51c` | T3-A3 Spot 定点模式：松手弹「定点模式 · 起点」输入框（预填落点采样），`edit_policy::parseSpotStart` 只接受非负十进制整数，确认才 `session.move`，取消/非法 → 状态栏「未执行：…」且工程不变；`Timeline::commitSpot` 可测入口 |
| 2026-12-22 | `d940ab6` | T3-A2 Shuffle 拖曳模式（仅同轨 v0）：`Session::applyShuffle` / `removeWithRipple` 单事务，拖动按落点插入并顺移、删除闭合空档；`Ctrl+单击`「拖曳」按钮切换 `shuffleLocked`（状态栏提示），锁定不 ripple；纯规划函数 `planShuffleMove` / `planShuffleRemove` |
| 2026-12-22 | `4532615` | T3-A1 四编辑模式脚手架：`EditMode{Shuffle,Slip,Spot,Grid}` 与 F1–F4 / Alt+1..4、`Shift+F4` 按住临时吸附；模式按钮文案改「拖曳/滑动/定点/网格」并去掉禁用；模式与吸附解耦（`grid` 只随吸附开关/网格尺寸/临时吸附变）；Slip 抓取不吸附、Grid 吸附；新增 `src/edit_policy.hpp` 与 `tests/edit_policy_cases.hpp` 挂入 `--self-test` |
| 2026-12-22 | `66f35b6` | T2 TimeRange 选区分层：新增 `struct TimeRange`，`Timeline::editSelection` 与 `playRange` 分离，新增 `setPlayRange/clearPlayRange`，`resetView()` 清空两者；既有测试字段等价改名 |
| 2026-12-22 | `926bb97` | T1 命令注册表 CommandSpec：`MainPanel::Command` 保持 0..19 原序并在末尾追加模式/工具/循环/复原/边界命令；32 项 `commandSpecs()` 统一名称、分类与默认键；菜单项自动填 `shortcutKeyDescription`，`keyPressed` 查表分发（`Ctrl+S` 保留在焦点守卫前，文本框/下拉框放行）；新增 `src/edit_policy.hpp` 骨架与 `tests/edit_policy_cases.hpp`（`edit-policy-result.json`），`run-workbench.py` 回显新报告 |
| 2026-12-22 | （无提交） | T0 基线：首次全量构建（JUCE 4,223 + Tracktion 1,436 源文件；宿主进程 PATH 过长致 VsDevCmd 截断，用精简 PATH 包装脚本绕行）；基线回归离线 31/21/3、工作区 42、交互 22（300 轮 2400 次编辑、10 次重开、音频误差 0） |
| 2026-12-15 | 未提交 | 数据根迁到 `D:\Apps\dawtools\data`（0.1.9）：`CMakeLists.txt` 的缓存变量 `STUDIO_DATA_ROOT` 默认值改为 `D:/Apps/dawtools/data`（同名编译宏随之改变，`build/editor` 的 CMakeCache 旧值已重置重配）；`workbench.cpp` 的 `--workspace` 校验仍按「源码 `build/` 或数据根下」；工作区 9 文件 / 62,047 B 迁至 `D:\Apps\dawtools\data`，逐文件 SHA-256 全等，旧目录备份后删除；`studioVersion`、`getApplicationVersion`、`project()` 与 `juce_add_gui_app` 版本升 0.1.9；快捷方式 `--workspace` 改指 `D:\Apps\dawtools\data\workspace` |
| 2026-12-15 | 未提交 | 运行数据统一到 `D:\Apps\dawtools\data`（0.1.8）：`CMakeLists.txt` 新增缓存变量 `STUDIO_DATA_ROOT`（默认 `D:/Apps/dawtools/data`）并注入同名编译宏，界面布局文件改由数据根读写（原写死指向源码树）；`workbench.cpp` 的 `--workspace` 校验由「仅限源码 `build/` 下」放宽为「源码 `build/` 或数据根下」；工作区由 `build/editor/ws` 迁至 `D:\Apps\dawtools\data\workspace`（8 文件 / 61,908 字节，逐文件 SHA-256 一致），布局文件迁至 `D:\Apps\dawtools\data\user-gui-layout.xml`；`studioVersion` 与界面版本标识升 0.1.8；桌面快捷方式工作区参数改指新路径。`STUDIO_SOURCE_ROOT` 仍指向源码仓，仅用于子进程路径校验 |
| 2026-11-05 | `36c4908` | 文件属性：补 COMPANY_NAME 为 l7feng |
| 2026-11-05 | `9f4f769` | 产品名统一为 DAW Tools 并接入程序图标 |
| 2026-11-01 | `6beb90f` | Stabilize GUI zoom gestures and isolate time selections |
| 2026-11-01 | `4b45a18` | Fix remote keyboard input and synchronize GUI edit ranges |
| 2026-11-01 | `96e177e` | Build Pro Tools-style native edit workspace |
| 2026-11-01 | `c9135b9` | Restore referenced VST3 state across cold project starts |
| 2026-11-01 | `2d334e0` | Guard freeze validity and render delivery; complete dynamic PDC and plugin workflows |
| 2026-11-01 | `9773a3c` | Guard render inputs and deadlines; preserve plugin and freeze snapshots |
| 2026-11-01 | `cd4fe04` | Add isolated background stem batches with transactional delivery |
| 2026-11-01 | `52d8042` | Verify tail and MIDI freeze; isolate shared-send bus stems |
| 2026-11-01 | `d9f0e72` | Add native track freeze with persistent verified project assets |
| 2026-11-01 | `cc72467` | Add isolated track and direct-bus stem rendering |
| 2026-11-01 | `d59f73a` | Verify plugin tail consistency and master recovery |
| 2026-11-01 | `1b2c560` | Reject unavailable plugins before export and verify state recovery |
| 2026-11-01 | `e28d8b4` | Verify MIDI controllers and transport cleanup; protect project recovery |
| 2026-11-01 | `b5e2d92` | Verify Tracktion MIDI tempo rendering and project roundtrip |
| 2026-11-01 | `478d2f9` | Validate deterministic MIDI VST3 timing without audio devices |
| 2026-11-01 | `26aa07f` | Add multi-track realtime stress and process telemetry |
| 2026-11-01 | `4e6f936` | Validate Tracktion transport on real ASIO audio callbacks |
| 2026-11-01 | `275396c` | Pin official ASIO SDK and validate native Steinberg capture |
| 2026-11-01 | `2abe1ac` | Stream capture to disk and verify crash recovery boundaries |
| 2026-11-01 | `31c9b97` | Add automated UR22C capture and discontinuity measurements |
| 2026-11-01 | `915eb3b` | Validate parallel-track PDC with deterministic VST3 delay |
| 2026-11-01 | `ddf58fb` | Verify S1 independent plugin instances and persisted bypass |
| 2026-11-01 | `79ccb62` | Verify Tracktion plugin chain with isolated backend probe |
| 2026-11-01 | `74b072a` | Improve editor layout and add desktop GUI launcher |
| 2026-11-01 | `b861fcb` | Validate deterministic VST3 gain and instance state roundtrip |
| 2026-11-01 | `4747a6f` | Add isolated VST3 scan worker and failure-tolerant supervisor |
| 2026-10-28 | `dbb94bc` | Build offline editing mixer and cancellable snapshot export |
| 2026-10-28 | `2669440` | Validate isolated native engine and offline signal roundtrip |
| 2026-10-28 | `9ccb2b5` | Establish pinned native toolchain and engine build baseline |
