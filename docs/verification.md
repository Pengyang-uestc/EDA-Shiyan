# 验证记录

日期：2026-11-02。Qt 6.11.1 MinGW 64 位（本地验证套件），GCC 13.1.0，CMake 3.30.5；组内规范主构建基线为 MSVC v143，Windows 11。

## 已执行

- 从独立英文目录配置并编译 eda_core、eda_core_demo、test_core；成功。
- 编译选项 `-Wall -Wextra -Wpedantic`；最终构建没有 C++ 编译警告。
- Qt Test：8 个业务测试，加 init/cleanup，共 10 passed，0 failed。
- CTest 注册运行：1/1 测试程序通过；一键脚本从新英文目录完整配置、构建、测试、演示通过。
- 命令行演示：4 焊盘、4 引脚、1 安装孔、5 类丝印；保存、索引、重载、规范编码比较通过。
- 中文文件路径、名称、引号、反斜杠、换行测试通过。
- 稳定 ID、超过 2^53 的 ID、深拷贝、非法引用、重复 ID、损坏数据、错误版本、文件截断、保存失败不覆盖、库重建及路径穿越拒绝通过。

测试源码：`tests/tst_core.cpp`。样例文件：`examples/footprints/example.fp`。文件格式按团队最终 D4，不使用 JSON 记录。

## 环境问题及处理

- 中文源码目录下，Qt moc 报 Cannot create / Invalid argument；切换到英文源码镜像后通过。
- 本机 CMake 在部分中文目录重复配置中以 -1073740791 退出；英文新目录完整构建通过。
- 已提供 scripts/build.ps1 自动创建英文临时源码副本，保留原目录且不覆盖既有构建。
- QTemporaryDir 默认沙箱临时位置在首次测试中无法原子保存；测试改为在当前可写测试工作目录创建临时目录后通过。
- CMake 的可选 WrapVulkanHeaders 未找到；本模块不使用 Vulkan，不影响配置、构建或运行。

## 未验证/不在范围

- 尚未在组内指定的 MSVC v143 套件上重建；本次实际验证使用已安装 MinGW Qt 套件。
- 未进行 GUI 展示、C 的工艺规则或完整 DIP-8 联调；需要 B/C 接入后共同验证。

## 实验二 A 核心增量

- Qt 6.11.1 MinGW 64 位，ASCII 路径副本配置成功；`eda_core` 与 `eda_core_demo` 编译通过，无编译警告。
- `test_core` 目标已成功编译但本轮没有运行自动化测试；Board/EDA-BRD/几何与 D4.6 round-trip 自动化覆盖仍需由 C 的测试任务补齐。
- 独立静态审阅发现的 2 项 Important 与 3 项 Minor 问题均已修复；修复后重新构建 core、demo 和 `test_core`，无编译警告。
- 中文源路径下 CMake 3.30.5 自动重新配置异常退出；英文路径构建成功。组内 MSVC v143 构建尚未验证。
- 独立 AI 代码审查不代替团队人工 review；未宣称接口已经三人冻结。
- 未推送到 GitHub，也未修改 main/dev 的远程状态。

独立代码审查：已由另一个 AI 审阅模型、读写、库管理、构建与测试，未发现阻止交付的实质性问题；该审查为静态审阅，运行验证由主执行者完成，仍需团队人工 review。

## 2026-11-09 实验二 A 验证

- Qt 6.11.1 MSVC x64、MSVC 19.44（v143）Release 成功构建 `test_core`、`eda_core_demo` 和 `eda_board_demo`。
- MSVC 和 MinGW 的 CTest 均通过。MSVC 的 Qt Test 报告 13 项通过（含初始化与清理），覆盖网表解析和引脚映射、几何距离、D4.6 底面变换、板文件读写及非法保存不覆盖。
- 样例演示输出 2 个元件、1 个网络、7 个板层、2 条走线、1 个过孔和 1 个覆铜区。

## 2026-11-16 根工程验证

- 基于 `integration/eda@e782ec8`，使用 Windows、MSVC 19.44.35229（v143）、Qt 6.11.1 MSVC x64、Ninja 和 Release 配置。在新的 ASCII 路径执行 `scripts/build.ps1 -Toolchain MSVC`。
- 全量构建完成 125 步，生成 `eda_gui.exe`。CTest 17/17 套件通过，耗时 4.55 秒，包含 offscreen 的 `b_gui`。脚本把测试临时文件放在构建工作目录，避免默认临时目录的保存失败。
- `eda_board_demo` 成功加载完整样例及板格式文档中的最小板。独立 GUI 截图命令在当前环境超时，GUI 验证证据为 `b_gui` 套件。
- 此结果覆盖整合基线。B 的 `a12cffd` 根路径移植已在 PR #14 完成，后续合并候选继续按全量 CTest 验收。

随后在合并 C 交付后的 `integration/eda@caf516b` 上，从新目录使用同一套 MSVC、Qt 及 Release 配置重跑。Ninja 完成 131 步，CTest 18/18 套件通过（4.74 秒）。新增的第 18 套件为 `c_services`。本次基线仍早于 B 的根路径移植。

## 2026-12-27 最终基线验证（PR #14 / #16 合并后）

- 基线 `integration/eda@d3b66b6`（PR #14 合并 `7b63f2c`、PR #16 合并 `d3b66b6`）。合入 `main` 时，`main@a12cffd` 对旧嵌套目录 `EDA-Shiyan-B-实验二/` 的 5 处 modify/delete 冲突按“修复已移植到根工程、删除嵌套目录”处理，合并结果与 `integration/eda@d3b66b6` 同树。
- Windows 11、MSVC 19.44（v143）、Qt 6.11.1 MSVC 2022 x64、Ninja、Release，在干净目录原地 cmake 配置并全量构建。
- Ninja 完成 131 步，生成 `eda_gui.exe`；`ctest` 18/18 套件通过（3.13 秒，含 offscreen 的 `b_gui`）。业务测试函数共 272 个（`b_gui` 19、`c_layer_service` 11、`c_services` 6）。
- `eda_gui --screenshot-dir` 在 Windows 原生平台生成 7 张实验二工作流截图，`--screenshot-lab1` 生成 4 张实验一截图，对应 `docs/images/b-workflow/`、`docs/images/c-lab1/`；`offscreen` 下中文字体显示为方框，截图需原生平台运行。
- 历史限制：当时 `RouteTool`/`ViaTool` 生成的走线与过孔未回填 net 标签。该问题已在 2026-12-29 的 PR #20 修复，当前从带网络起点创建的走线/过孔会继承网络；无网络起点仍保持未分配。

## 2026-12-29 手工证据补齐后的验证

- 在 `docs/final-gaps` 分支（基于 `main@6129703`）改动截图入口与库筛选框对象名后，MSVC 19.44 + Qt 6.11.1 x64 Release 增量构建通过，`ctest 18/18` 套件通过，业务测试函数仍为 272 个。
- `eda_gui --screenshot-cases` 使用独立临时库生成 16 张 TC-01A/03/09/10 截图，不读写用户 AppData 元件库；退出后临时库自动清理。

## 2026-12-29 完善缺口后的验证

- 在分支 `fix/final-gaps-2`（基于 `main@cc536e3`）实现：走线/过孔从起点继承网络、`PlaceTool` 支持只摆放选中实例（`InstanceLayoutOptions::instanceIndices`）、文件菜单模板新建、库筛选匹配 ID、属性面板编辑实例旋转/板面与覆铜网络/间距/优先级，并同步测试与文档。
- Windows 11、MSVC 19.44（v143）、Qt 6.11.1 MSVC 2022 x64、Ninja、Release，在 `D:/EDA-Shiyan` 删除 `build/` 后原地干净全量构建 131 步，无编译警告；`ctest` 18/18 套件通过（3.49 秒，含 offscreen 的 `b_gui`）。
- 业务测试函数 279 个（`b_gui` 25、`c_layout_service` 8，另有 `b_gui` 的 `initTestCase` 入口）；新增 `libraryFilterMatchesId`、`placeToolRespectsSelection`、`routeToolAssignsPadNet`、`viaToolAssignsPadNet`、`templatesHaveGuiEntry`、`propertyPanelEditsInstanceAndPour` 与 `selectedInstanceOnly`。
- 在 Windows 原生平台重新运行 `--screenshot-dir`、`--screenshot-lab1`、`--screenshot-cases`：7 张工作流截图中 `06-drc-results.png` 更新为只含 1 条 `TRACK_TRACK_CLEARANCE`（4.500 / 7.874 mil），其余 6 张与 4 张实验一截图字节一致，`--screenshot-cases` 在原生平台重新生成 16 张用例截图，逐张像素对比后只有 `tc-03-library-deleted.png` 有实质更新，其余 12 张仅临时库路径文字不同、3 张字节一致，已保留仓库原图以避免无意义 diff；`--screenshot-cases` 仍使用独立临时库，不改动 AppData。
- 旧记录“走线/过孔未回填 net 标签”的限制已由本次实现消除；起点不在带网络对象上时仍保持未分配网络。
- 新增 `scripts/render_report_images.py`，运行 `build/eda_core_demo.exe` 与 `build/eda_board_demo.exe` 的实际输出并重新渲染 A 报告 4 张证据图，输出与仓库现有图片字节一致（脚本会尝试 `--qt-bin`、环境变量 `QT_BIN`、`PATH` 或默认 Qt 路径，并需要 Pillow）。
