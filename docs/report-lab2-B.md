# 实验二 印制电路板的绘制与电气连接——实验报告（B）

> 状态：正文已成稿，截图已补（2026-12-27）
> 姓名：（B 同学）　班级：（待填）　学号：（待填）
> 本人角色：B（图形与交互）

---

## 封面

- 课程：EDA 软件设计 I
- 实验：实验二 印制电路板的绘制与电气连接
- 姓名：（B 同学）
- 班级：（待填）
- 学号：（待填）
- 日期：2026 年 12 月

---

## 一、本人在本实验中的工作

本人负责实验二的**PCB 画布、面板控件与交互工具**：不实现 A 的 Board 文件格式，也不实现 C 的布局/布线/覆铜/DRC 算法，而是把它们接入界面并处理渲染、交互、撤销和定位。具体代码：

| 文件 | 内容 |
|---|---|
| `render/canvas.h/.cpp` | PCB 模式绘制板框、层组、实例、走线、过孔、覆铜与选择/拾取 |
| `render/board_tools.h/.cpp` | `PlaceTool`、`RouteTool`、`ViaTool`、`PourTool` |
| `app/panels.h/.cpp` | 两级层组树、分析与检查（DRC/连通）面板、库/属性面板的 PCB 部分 |
| `app/main_window.h/.cpp` | PCB 示例、导入网表、层组编辑、DRC/连通、布线模式、截图入口 |
| `app/services.h` | 服务角色与服务注入接口 |
| `app/demo_documents.h/.cpp` | 2400×1400 示例板夹具 |
| `tests/tst_b.cpp` | 板画布、层树、DRC/连通面板、布线/过孔、网表导入等用例 |

---

## 二、实验目的

1. 理解 PCB 画布的多层叠加渲染：板框、铜层、丝印、阻焊、实例、走线、过孔、覆铜。
2. 掌握层与层组的界面组织：两级树、可见性、当前层、增删改和颜色/顺序。
3. 掌握工具型交互的状态管理：临时会话 Board、预览、提交与一次撤销。
4. 掌握分析结果（DRC、连通检查）到界面列表和画布对象的定位映射。
5. 理解界面与业务算法分离：B 只管画与交互，布局/路径/校验结果由 C 的服务提供。

---

## 三、实验原理

### 3.1 多层渲染与拾取

PCB 模式按层顺序绘制板框、覆铜（位于走线和元件下方）、丝印、走线、过孔和实例。每个板层有自己的颜色和可见性，选择集和当前层是会话状态。拾取时按屏幕坐标判断实例、走线、过孔、覆铜的先后顺序，并跳过隐藏层对象；拖动或框选只作用于可见对象。

### 3.2 层组树与角色

层模型由 C 的 `LayerModel` 提供语义，B 的 `LayerPanel` 用 `QTreeView` 展示两级结构：组节点只负责结构（`IsGroupRole`、`GroupIdRole`、`StackOrderRole`），层节点负责名称、颜色、类型、可见性和当前层（`LayerIdRole`、`LayerColorRole`、`LayerTypeRole`、`StackOrderRole`）。新增/删除/改名/颜色/顺序修改都先复制一份 Board，调用 `LayerService`，再作为一条 `ReplaceBoardCommand` 提交；标准层和标准组的保护由服务拒绝，界面只提示错误。

### 3.3 命令与会话

Board 修改同样使用快照命令 `ReplaceBoardCommand`，保留 Track/Via/Pour 的稳定 ID。工具（`PlaceTool`、`RouteTool`、`ViaTool`、`PourTool`）实现 `ITool`，在 `activate` 时取得 `DocumentContext*`，通过 `requestRepaint` 请求刷新。`RouteTool` 在第一次点击时复制一份临时 Board，后续多段走线和过孔都记在临时副本里，按 `Enter` 或右键（`finishRoute`）才一次性提交成一条命令，因此一次撤销即可回退整条跨层走线。

### 3.4 布线模式与过孔

`RouteTool` 使用 C 的 `orthogonalPath` 生成路径，支持 `HV`、`VH`、`Z_H`、`Z_V` 四种正交模式，可用工具栏或 `Alt+1`～`Alt+4` 切换，路径点列严格正交。布线会话中按 `V` 在当前点放一个过孔并切换到另一个可见铜层继续走线；独立的“放置过孔”工具 `ViaTool` 用于没有连续布线会话时的单次换层。过孔和走线一样随会话一起提交、一起撤销。

### 3.5 分析面板与对象定位

“设计规则检查”“连通检查”由主窗口直接调用 C 的 `eda::runDrc`、`eda::analyzeConnectivity`，结果交给 `AnalysisPanel` 分组展示：DRC 的 `violations` 按间距违规列出 code、实测值、要求值，解析失败单独一组；连通检查列出每个网络的物理分量数、短路和解析错误。列表项携带对象引用（实例 refdes、走线/过孔/覆铜 ID），双击后 `MainWindow::selectAnalysisObject` 在画布中选中对应对象。

### 3.6 网表导入与保存校验

“导入网表”由主窗口读 `.net`，调用 C 的网表服务解析 `COMP/NET`，验证元件库中存在对应封装、引脚到焊盘的映射有效，再生成/更新 Board 的实例与网络；重复导入或替换封装不兼容时给出错误且不改动现有 Board。保存 `.brd` 前调用 `validateBoard`，错误阻止保存并定位对象。

---

## 四、实验内容

1. PCB 示例与画布：板框、层组、实例、走线、过孔、覆铜的绘制、缩放平移、选择/框选/拖动/删除。
2. 层组面板：两级树、组与层增删改、颜色与排序、可见性与当前层。
3. 网表导入：`.net` 解析、封装与引脚校验、实例/网络生成。
4. 工具栏工具：自动摆放、正交走线（四种模式）、放置过孔、覆铜区域。
5. 分析面板：设计规则检查、连通检查、双击定位。
6. 撤销/重做：全部 Board 修改及工具提交都进入命令栈。
7. 文件：打开/保存 `.brd`，保存前校验。
8. 测试与截图：`b_gui` 套件、`--screenshot-dir` 工作流截图、`--screenshot` 单张截图。

---

## 五、实验步骤

### 5.1 需求分析

- 从 PPT 提取：层组管理、组织元件/走线/过孔、多元件简单布局、引脚电气连接、覆铜绘制与管理、覆铜避让。
- 从分工方案确认：A 负责 Board/文件，B 负责画布/面板/交互，C 负责布局、布线路径、连通、DRC、覆铜服务。
- 交互口径：手动正交布线必做；自动布局/布线由 C 的算法提供，界面负责触发与撤销。

### 5.2 详细设计

- 画布不直接调算法：所有工具只通过 `ITool` 接收画布事件，提交结果时调 `pushCommand`。
- 层树由 C 的 `LayerModel` 驱动，`LayerModelService` 只做角色映射与刷新。
- DRC/连通结果只读展示，不反向修改模型；定位通过选择集完成。
- 截图入口走真实界面路径：加载示例板 → 导入网表 → 连通检查 → 自动摆放 → Z_V 走线预览 → 提交跨层布线 → 覆铜 → DRC → 保存重载。

### 5.3 代码实现

| 步骤 | 文件 |
|---|---|
| PCB 画布与拾取 | `render/canvas.h/.cpp` |
| 工具接口与实现 | `render/tool.h`、`render/board_tools.h/.cpp` |
| 层树与分析面板 | `app/panels.h/.cpp` |
| 主窗口流程与截图 | `app/main_window.h/.cpp` |
| 命令 | `feat_pcb/board_commands.h/.cpp` |
| 服务角色与接入 | `app/services.h` |

### 5.4 测试用例

| 用例 | 场景 | 预期 |
|---|---|---|
| `boardToolsCommitAndUndo` | 自动摆放、跨层走线、过孔会话 | 一次撤销回退全部提交 |
| `boardSnapshotUndo` | Board 实例移动命令 | 撤销/重做保留稳定 ID |
| `boardLayerServiceAndHitTest` | PCB 模式读取 7 层、实例/走线/覆铜命中 | 命中与选择正确 |
| `boardFileRoundTrip` | 使用库 resolver 保存/重载 `.brd` | 编码一致 |
| `netlistImportBuildsBoard` | COMP/NET 导入 | 实例/网络生成，重复导入去重 |
| `netlistImportRejectsIncompatibleFootprintReplacement` | 替换为不兼容封装 | 拒绝并保持原 Board |
| `routeModesProduceStrictOrthogonalPaths` | 四种正交模式 | 点列与 C 的 `orthogonalPath` 一致且严格正交 |
| `layerTreeSupportsGroupAndLayerEditing` | 两级层树增删改与颜色/顺序 | 模型与面板一致、撤销恢复 |
| `drcAndConnectivityPanelsMapObjects` | DRC/连通列表与对象定位 | 列表项可定位到实例、走线、过孔、覆铜 |

实际测试命令：

```text
ctest --test-dir build --output-on-failure
```

结果：18 个套件全部通过，其中 `b_gui` 25 个业务用例通过（另有 `initTestCase` 入口）。

---

## 六、实验结果

截图由 `eda_gui --screenshot-dir docs/images/b-workflow` 在 Windows 原生平台自动生成，全部经过真实界面操作：

| 编号 | 内容 | 截图 |
|---|---|---|
| 图 1 | 层组面板：Top/Bottom/Mechanical 两级树与 PCB 示例 | ![图 1 层组与层树](images/b-workflow/01-layer-tree.png) |
| 图 2 | 导入网表后运行连通检查：N001 未连通、2 个物理分量 | ![图 2 网表与连通检查](images/b-workflow/02-netlist-connectivity.png) |
| 图 3 | 自动摆放：两个实例不重叠且在板框内 | ![图 3 自动摆放](images/b-workflow/03-auto-layout.png) |
| 图 4 | Z_V 正交走线预览（虚线为 U1.1 到拐点的路径） | ![图 4 Z_V 走线预览](images/b-workflow/04-z-route.png) |
| 图 5 | 顶层走线 → 过孔换底层 → U2.2 提交后连通检查通过，右侧新建覆铜 | ![图 5 跨层布线、连通与覆铜](images/b-workflow/05-copper-pour.png) |
| 图 6 | DRC 列表：1 条故意加入的 `TRACK_TRACK_CLEARANCE`（实测 4.500 / 要求 7.874 mil） | ![图 6 DRC 结果](images/b-workflow/06-drc-results.png) |
| 图 7 | 保存 `.brd` 后重载：实例、走线、过孔、覆铜一致 | ![图 7 保存并重载](images/b-workflow/07-save-reload.png) |

数据结果：

- 层组面板默认 3 组/7 层，标准层/组保护生效，组与层的增删改可撤销。
- 导入网表后连通检查显示 N001 未连通（2 个物理分量）；提交顶层走线 + 过孔 + 底层走线后显示“所有网络单连通，没有短路”。
- 保存并重载后板级信息仍为 2 个实例、2 条走线、1 个过孔、1 个覆铜。
- 图 6 只有 1 条 `TRACK_TRACK_CLEARANCE`（实测 4.500 / 要求 7.874 mil），是演示时人为加入的未分配网络冲突走线；已布走线与过孔从起点焊盘继承了 `N001`，不再产生 PAD_TRACK/VIA_TRACK 零间距误报。

---

## 七、心得体会

**界面能显示不等于交互闭环。** 层组树、DRC 列表和布线工具都同时涉及模型、会话状态和撤销栈三层状态。如果面板直接改数据，画布和存盘结果迟早分叉。本轮把所有持久化修改统一落到 Board 快照和 `ReplaceBoardCommand`，会话状态留在 `DocumentContext`，分析结果只作为只读投影。

**占位服务不能长期留在主路径。** 把 C 的制造校验接入保存流程后，错误能定位到具体焊盘；层模型接入后，面板不再自己拼组名。B 只处理交互和角色映射，规则与层数据保持单一来源。

**工具会话要可回滚。** `RouteTool` 一开始只做单段走线，无法跨层；改成在临时 Board 上累积多段走线和过孔、结束时一次提交后，撤销语义自然正确，预览也能直接画临时结果。`PlaceTool` 以点击位置为布局原点：没有选中实例时用 `layoutInstances` 对全部实例重新做规则网格布局，选中实例时只重排选中实例并保持其余实例原位；只改 `Instance.pos`，重复触发会重新排列、不保留手工布局。

**起点决定网络。** 布线工具早先生成的走线/过孔没有 net 标签，DRC 会把它们与接触焊盘报成零间距；后来在 `RouteTool`/`ViaTool` 中注入 `FootprintResolver`，起点落在焊盘或既有走线/过孔上时按焊盘引脚→网络表继承网络，既消除了误报，也让 DRC 能正确按同网/异网判定。

**测试要覆盖行为而不是控件存在。** 隐藏层框选、网表导入后的保存有效性、过孔与多段走线一次撤销，只有行为测试才暴露问题。截图自动化也反过来迫使我们把界面结论做成可重复输出。

**仍保留的边界。** 若布线起点不在任何带网络的对象上（例如空白铜皮），走线/过孔仍保持未分配网络，DRC 会按异网对待；当前 GUI 没有给走线/过孔直接改 net 的入口，需要从焊盘或已有同网对象起笔。

---

## 八、AI 使用记录

| 日期 | 工具 | 提示词摘要 | 生成/修改内容 | 自己改了什么 | 如何验证 |
|---|---|---|---|---|---|
| 2026-11-16 | Claude Code | B 集成任务 B-1～B-9 | 移植 `a12cffd`、两级层树、DRC/连通面板、ViaTool、四种布线模式、`--screenshot-dir` | 逐项核对服务角色和对象定位，逐张检查截图 | `ctest 18/18`，`b_gui` 19 用例 |
| 2026-12-27 | Claude Code | 改进工作流截图、补 B 报告 | 截图流程提交真实跨层走线并运行真实 DRC；补两份 B 报告正文 | 核对截图内容与正文数据，记录未回填 net 的限制 | `eda_gui --screenshot-dir`，`ctest 18/18` |
| 2026-12-29 | Claude Code | 完善剩余缺口 | 走线/过孔网络继承、选中实例摆放、模板菜单、库筛选、实例/覆铜属性编辑 | 核对网络继承与属性命令、重生成截图与测试 | `ctest 18/18`，`b_gui` 25 用例 |

> 2026-11-02、11-09 的早期画布/工具开发记录见仓库 B 的历史提交与旧版 `EDA-Shiyan-B-实验二/docs/`；当时的工具与提示词以 B 本人记录为准。详细记录见仓库 `docs/ai-log.md` 与 `docs/B-实现与验收.md`。

---

## 九、附录

- `render/canvas.h/.cpp`、`render/tool.h`、`render/board_tools.h/.cpp`
- `app/main_window.h/.cpp`、`app/panels.h/.cpp`、`app/services.h`
- `feat_pcb/board_commands.h/.cpp`
- `app/demo_documents.h/.cpp`
- `tests/tst_b.cpp`
- `docs/images/b-workflow/`
- `docs/B-实现与验收.md`
