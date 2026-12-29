# AI 使用记录

## 2026-11-02 · A 部分

- 工具：Codex；模型：GPT-6 Luna。
- 用户请求：按三人分工方案完成实验一 A 部分，并提供现有 GitHub 仓库及 Qt 安装信息。
- 生成内容：core 模型、行式文件读写、目录库、Qt Test、CMake、命令行演示和使用文档。
- 根据仓库资料修订：Status/Result 错误约定、Silk 命名、EDA-FP 头、独立 units.h。
- 验证：实际编译与测试结果见 verification.md；发现本机工具在中文路径下的问题，使用英文目录验证。
- 人工修改与审阅：尚待本人完成，不将 AI 自查记成人工 review；提交/合并前需理解核心实现并与 B/C 核对接口。

## 2026-11-09 · 实验二 A

- 工具：Codex。请求：按小组分工完成实验二 A 部分。
- 生成内容：独立 COMP/NET 解析、引脚到焊盘映射、DRC 距离原语、联调样例及回归用例。
- 实际验证：MSVC v143 构建、CTest 和样例演示均通过。人工审阅由小组完成。

## 2026-11-16 · A 组整合交付

- 使用 Codex 核对整合分支和功能分支，恢复文档，更新根工程构建说明、板文件格式和两份 A 组报告正文。
- Codex 协助调整 PowerShell 构建脚本并比较 B 的四处 core 修复。构建实测与移植复核分别记录在 verification.md 和 core-port-review.md。

## 2026-11-02 · C 实验一（封装规则与模板）

- 工具：Claude Code。请求：按三人分工完成实验一 C 的封装校验与标准模板。
- 生成内容：`validateFootprint` 初稿、DIP-8/DIP-16/RAD-0.1/AXIAL-0.4 模板、`manufacturing_rules` 阈值、Qt Test 和 `footprint-spec.md`。
- 人工修改：环宽按下限、非正方形圆被拒、稳定 `PadId`、模板生成后再跑制造校验。
- 验证：MSVC v143 + Qt 6.11.1，`ctest` 通过；详见 `docs/report-lab1-C.md`。

## 2026-11-09 · C 实验二（板级规则与算法）

- 工具：Claude Code。请求：完成层组、布局、布线、覆铜、连通、DRC、网表导入和板级校验，并搭两份报告框架。
- 生成内容：`feat_pcb` 各模块和对应 `tests/tst_*.cpp`，两份 C 报告正文骨架。
- 人工修改：铜体距离扣走线宽度/过孔半径、THT 连所有铜层、`Instance.pos` 与包围盒转换、凹形板框、覆铜 `rebuild` 只校验不填充。
- 验证：当时基线 `ctest 16/16`；详见 `docs/report-lab2-C.md`。

## 2026-11-16 · C 服务适配与文档

- 工具：Claude Code。请求：把 C 的校验和层模型接到 B 的 `IValidationService`/`ILayerService`，补 DRC 列表映射和测试。
- 生成内容：`app/manufacturing_services`（PR #14 合并后并入 `app/c_services`）、`feat_pcb/drc_report`、`tests/tst_c_services.cpp`、`docs/C-模块与接口.md` 和两份报告正文。
- 人工修改：服务角色重映射、错误码前缀 `[CODE] message`、空 resolver 兜底、测试改 `QTEST_MAIN` 并加 offscreen。
- 验证：`integration/eda` 基线 `ctest 18/18`，共 265 个测试入口（264 个业务函数 + `b_gui` 的 `initTestCase`）；B 的集成分支 rebase 后仍 `18/18`。

## 2026-12-05 · C 测试计划与文档核对

- 工具：Claude Code。请求：按当前根工程核对测试计划，补齐团队 AI/接口记录。
- 生成内容：`docs/test-plan.md` v2.0（18 个套件、265 个测试入口、GUI 已知缺口）、C 的 AI 记录和接口变更条目。
- 人工修改：纠正旧路径、旧套件数和不可执行的 GUI 步骤；未改代码。
- 验证：套件名和用例数对照 `CMakeLists.txt` 与 `tests/` 逐个核对。

## 2026-12-27 · C 审核合并与收尾

- 工具：Claude Code。请求：审核并合并 PR #14，继续完成截图、报告与文档收尾（B 的任务一并交接）。
- 生成内容：`--screenshot-lab1` 截图入口与 4 张实验一截图；改进 `--screenshot-dir` 为真实跨层布线 + 真实 DRC 并重新生成 7 张截图；补 C 两份报告截图、新建 B 两份报告正文、更新 `docs/B-实现与验收.md` 与 `docs/test-plan.md` v2.1。
- 人工修改（AI 审查后修订）：图 6 零间距违规分 PAD_TRACK/VIA_TRACK 两类说明；修正构建脚本参数；`PlaceTool` 与拾取范围措辞；重载后状态栏提示；冲突走线命令成功检查；删除无依据的早期 B AI 记录行。
- 验证：PR #14 在 `D:\EDA-Shiyan-B2` 干净构建 MSVC 19.44 + Qt 6.11.1 x64 Release，`ctest 18/18`，272 个业务测试函数；合并提交 `7b63f2c`；两套截图用原生平台重新生成并逐张检查。

## 2026-12-29 · C 补齐手工证据与 A 报告

- 工具：Claude Code。请求：除 B 两份报告身份字段外，补齐剩余手工证据、A 报告正文与截图等不足。
- 生成内容：`eda_gui --screenshot-cases` 截图入口（独立临时库，不改 AppData）与 16 张 TC-01A/03/09/10 用例截图（`docs/images/c-cases/`）；`librarySearchEdit` 对象名便于自动筛选；重写 `report-lab1-A.md`、`report-lab2-A.md` 并生成 4 张演示/文件证据图；`test-plan.md` 升至 v2.2。
- 人工修改（AI 审查后修订）：用例截图改用临时库并重置 TC-03 画面、补状态栏提示；修正 A 报告中未引用焊盘校验规则与几何用例归属；注明证据图是渲染图。
- 验证：干净重建后 `ctest 18/18`，272 个业务测试函数；`eda_core_demo`/`eda_board_demo` 实际运行输出与截图一致。

## 2026-12-29 · C 完善剩余缺口

- 工具：Claude Code。请求：补齐除 A/B 报告身份字段之外的全部剩余不足（文档口径、功能缺口、验证与仓库卫生）。
- 生成内容：走线/过孔从起点焊盘继承网络；`PlaceTool` 选中实例时只摆放选中实例（`layout_service` 增加 `instanceIndices`）；文件菜单“从模板新建”；库筛选匹配显示名或 ID；属性面板实例旋转/板面与覆铜网络/间距/优先级编辑；对应 `b_gui`/`c_layout_service` 用例 7 个；同步更新 README、A/B/C 模块文档、测试计划 v2.3、B/C 实验二报告、接口变更记录与验证记录，并重生成工作流与用例截图。
- 人工修改（AI 审查后修订）：冲突走线改为未分配网络避免 `validateBoardStructure` 拒绝；首次构建补齐 `core/geometry.h` 与 `core/board.h` 包含并消除 Qt 6.11 `invalidateFilter` 弃用警告；TC 证据行按现有截图逐条对齐，明确未另存哪些截图。
- 验证：MSVC 19.44 + Qt 6.11.1 x64 Release 构建 0 警告，`ctest 18/18`，279 个业务测试函数；原生平台重新生成截图。
