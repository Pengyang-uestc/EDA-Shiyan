# B 图形与交互模块实现与验收

本文档对应基于 `main@cc536e3` 的 `fix/final-gaps-2` 根工程（`integration/eda` 已在 PR #17 合入 `main`），记录 B 组完成的界面、交互、服务接入、测试和截图材料。代码目标仍是 Qt 6.11.1 Widgets、QPainter 和 C++17。

## 2026-11-16 增量

- 将 `a12cffd` 中的框选、丝印层映射、编辑器状态同步、网表引用校验和 core 健壮性修复重放到根工程。
- 删除 `LocalLayerService` 与 `StructuralValidationService` 两个占位路径，改为接入 C 的制造校验和层模型。
- 层面板改为两级树，支持层组和层的增删改、颜色与排序调整，所有写操作通过 `ReplaceBoardCommand` 进入撤销栈。
- 增加设计规则检查和连通检查面板，违规项可按对象类型定位到实例、走线、过孔或覆铜。
- 正交走线支持 `HV`、`VH`、`Z_H`、`Z_V` 四种模式，并支持同一布线会话内放置过孔、换层继续走线、一次撤销。
- 增加自动化截图入口 `--screenshot-dir`，生成 7 张工作流截图。

## 2026-12-29 完善增量

- 走线与过孔继承起点网络：`RouteTool`/`ViaTool` 构造时注入 `FootprintResolver`，起点在焊盘或既有走线/过孔上时回填 `net`，DRC 不再对正常布线报零间距误报；起点不在带网络对象上时仍为未分配网络。
- `PlaceTool` 读取当前选择：选中实例时只摆放选中实例，未选中时仍重排全部实例（`InstanceLayoutOptions::instanceIndices`）。
- 文件菜单新增“从模板新建”（DIP-8、DIP-16、RAD-0.1、AXIAL-0.4）；库面板筛选同时匹配显示名与 ID。
- 属性面板新增实例属性（旋转、板面）与覆铜属性（网络、间距、优先级）编辑，均经 `ReplaceBoardCommand` 提交，可一次撤销。
- `b_gui` 用例由 19 增至 25，`c_layout_service` 由 7 增至 8。

## 实验一：封装编辑器界面与交互

B 组负责的封装界面由画布、元件库、属性和图层面板组成。画布使用统一的 world/screen 变换处理缩放、平移、网格吸附和对象拾取；焊盘可选择、框选、拖动和调整尺寸。属性面板负责编辑焊盘编号、形状、坐标、尺寸、钻孔、阻焊、间距、圆角和所属层。

本轮修复保证：隐藏层的焊盘不会被框选；框选预览使用真实的屏幕坐标；拖动或属性编辑在失败时不会写入文档；绘图模式被关闭后，工具栏按钮与画布状态保持一致。丝印线、矩形和多边形在顶层铜作为当前层时会自动落到对应丝印层，底面同理。

封装保存流程现在调用 C 的制造校验。钻孔、环宽、阻焊开窗、间距、丝印线宽和悬空焊盘等问题会进入错误或警告列表，错误会阻止保存。

## 实验二：PCB 编辑器界面与交互

PCB 画布绘制板框、层组、实例、走线、过孔和覆铜。层面板从 C 的 `LayerModel` 语义映射为 B 的 `ServiceRoles`，形成两级树：组节点只负责结构，层节点负责可见性和当前层。新增的层组、层、颜色和顺序修改均先复制 Board，再调用 `LayerService`，最后作为一条 `ReplaceBoardCommand` 提交。

分析与检查面板分为 DRC 和连通检查两类。DRC 展示 `violations` 与解析失败 `errors`，记录 code、实测值、要求值和对象定位信息；连通检查展示每个网络的物理分量数量、未连通网络、短路和解析错误。双击列表项会在画布中选中对应实例、走线、过孔或覆铜。

正交走线默认使用 `HV`，菜单和快捷键 `Alt+1` 至 `Alt+4` 可切换四种模式。布线会话先保存在临时 Board 中，单击继续添加线段，按 `V` 放置过孔并切换铜层，按 `Enter` 或右键完成。提交时只生成一条撤销命令，因此一次撤销可以完整回退多段走线和过孔。独立的“放置过孔”工具用于没有连续布线会话时的单次换层操作。

## 验收对照

| 任务 | 本轮结果 |
|---|---|
| B-1 移植 a12cffd | 根路径下的 app、render、tests、core 修复已移植；B GUI 用例增加并通过 |
| B-2 替换占位服务 | `ManufacturingValidationService`、`LayerModelService` 接入 `app/main.cpp` |
| B-3 层组管理 UI | 两级树、组和层增删改、颜色与顺序、撤销命令已完成 |
| B-4 DRC 与连通面板 | 菜单、F8/F9、分项列表、对象定位已完成 |
| B-5 过孔与换层 | 布线会话内 `V` 放孔换层，独立过孔工具已完成 |
| B-6 布线模式 | `HV`、`VH`、`Z_H`、`Z_V`，快捷键 `Alt+1` 至 `Alt+4` |
| B-7 GUI 测试 | 层树、DRC、连通、过孔、布线模式和 B-1 回归用例已纳入 ctest |
| B-8 截图素材 | `docs/images/b-workflow/` 下 7 张 PNG |
| B-9 报告正文 | `docs/report-lab1-B.md`、`docs/report-lab2-B.md`（2026-12-27 补齐） |

## 自动化命令

按 README 在 Visual Studio x64 Developer PowerShell 中原地构建：

```powershell
$qt = 'D:/Qt/6.11.1/msvc2022_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=cl "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

源码路径含中文时可用 `scripts\build.ps1 -QtRoot $qt -Toolchain MSVC`；该脚本把源码复制到新的纯 ASCII `WorkRoot` 并在其中构建和测试，产物不在仓库的 `build` 目录。

全量截图（Windows 原生平台，保证中文字体；`QT_QPA_PLATFORM=offscreen` 下中文会显示为方框）：

```powershell
.\build\eda_gui.exe --screenshot-dir .\docs\images\b-workflow
```

2026-11-16 验证使用 Qt 6.11.1 MinGW 64 位、GCC 13.1.0 和 Ninja，`ctest` 17/17 通过。2026-12-27 在合并候选上使用 Qt 6.11.1 MSVC 2022 x64（MSVC 19.44，v143）、Ninja 和 Release 重新配置并全量构建，`ctest` 18/18 通过，`b_gui` 19 个业务用例全部通过（另有 `initTestCase` 入口）。

截图文件：

- `01-layer-tree.png`：两级层组树与 PCB 示例
- `02-netlist-connectivity.png`：网表导入后的连通结果（N001 未连通、2 个物理分量）
- `03-auto-layout.png`：自动摆放后的实例布局
- `04-z-route.png`：`Z_V` 布线预览（U1.1 到拐点）
- `05-copper-pour.png`：跨层走线（顶层 + 过孔 + 底层）提交后连通通过，右侧为新建覆铜多边形
- `06-drc-results.png`：真实 DRC 违规列表（含演示加入的 1 条 `TRACK_TRACK_CLEARANCE`）
- `07-save-reload.png`：保存并重载后的界面（2 实例、2 走线、1 过孔、1 覆铜）

截图流程在 2026-12-27 改为提交真实跨层走线并运行真实 DRC；2026-12-29 起 `RouteTool`/`ViaTool` 会从起点焊盘继承 `N001`，图 6 重新生成后只保留 1 条故意加入的 `TRACK_TRACK_CLEARANCE`（4.500 mil / 要求 7.874 mil，N001 走线与未分配网络的冲突走线），不再出现 PAD_TRACK/VIA_TRACK 误报。

## 心得体会

这次整合最重要的认识是，界面能显示不等于交互闭环。层组树、DRC 列表和布线工具都涉及模型、会话状态和撤销栈三层状态，如果只在面板里直接修改数据，画布和存盘结果迟早会分叉。因此本轮把所有持久化修改统一落到 Board 快照和 `ReplaceBoardCommand`，会话状态仍留在 DocumentContext，分析结果只作为只读投影。

第二个体会是占位服务不能长期留在主路径。把 C 的制造校验接入保存流程后，错误能定位到具体焊盘；层模型接入后，面板不再自己拼接组名。这样 B 只处理交互和角色映射，制造规则与层数据保持单一来源。

第三个体会是测试要覆盖行为而不是只覆盖控件存在。隐藏层框选、网表导入后的保存有效性、过孔与多段走线一次撤销，这些问题只有通过行为测试才会暴露。截图自动化和对象定位列表也反过来说明，界面结论需要可重复的输出来支撑。

## AI 使用记录

- 读取任务清单并提取 B-1 至 B-9，核对 `integration/eda` 中 C 接口的实际存在情况。
- 对照 `a12cffd` 和根工程，手工合并路径变化后的 9 个修复文件，避免恢复嵌套实验目录。
- 使用编译错误定位服务适配器的生命周期、Qt 模型角色和测试类型问题。
- 使用 Qt Test 逐项验证层树增删改、DRC/连通列表、过孔换层、四种正交模式和旧功能回归。
- 使用 `--screenshot-dir` 生成七张原生 Windows 截图，并逐张检查布局、字体、遮挡和内容。
- 2026-12-27：把工作流截图改为真实跨层布线 + 真实 DRC，补 `report-lab1-B.md`、`report-lab2-B.md`。
