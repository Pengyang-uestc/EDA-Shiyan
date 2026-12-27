# 实验一 电路板元件封装的设计与管理——实验报告（B）

> 状态：正文已成稿，截图已补（2026-12-27）
> 姓名：（B 同学）　班级：（待填）　学号：（待填）
> 本人角色：B（图形与交互）

---

## 封面

- 课程：EDA 软件设计 I
- 实验：实验一 电路板元件封装的设计与管理
- 姓名：（B 同学）
- 班级：（待填）
- 学号：（待填）
- 日期：2026 年 12 月

---

## 一、本人在本实验中的工作

本人负责实验一的**图形界面与交互**：不修改 A 的封装模型和文件格式，也不实现 C 的工艺规则和标准模板，而是把模型、校验和库服务接到 Qt Widgets 应用里。具体代码：

| 文件 | 内容 |
|---|---|
| `app/document_context.h/.cpp` | 会话状态、选择集、信号与命令入口 |
| `app/document.h`、`app/documents.cpp` | 封装文档、当前层、网格吸附、撤销栈 |
| `app/commands.h` | `EdaCommand` 命令基类 |
| `feat_fp/basic_commands.h/.cpp` | 封装快照编辑命令 |
| `app/main_window.h/.cpp` | 主窗口、菜单、工具栏、文件操作与命令构造 |
| `app/panels.h/.cpp` | 元件库、属性、层和图层面板控件 |
| `app/services.h`、`app/local_services.h/.cpp` | 库/层/校验服务接口与本地适配器 |
| `app/demo_documents.h/.cpp` | 画布与交互测试用的演示夹具 |
| `render/tool.h` | `ITool`、`ToolEvent`、`CanvasView` 扩展点 |
| `render/canvas.h/.cpp` | QPainter 画布、坐标变换、绘制、拾取与交互 |
| `tests/tst_b.cpp` | GUI 命令、吸附、映射、面板、截图用例 |

---

## 二、实验目的

1. 熟悉 Qt 6 Widgets、QPainter 与 C++17 的项目组织方式。
2. 理解封装对象的可视化表达：焊盘形状、钻孔、阻焊外框、安装孔、各类丝印图元。
3. 掌握模型坐标（mil，Y 向上）与屏幕坐标（像素，Y 向下）之间的统一变换。
4. 掌握选择、框选、拖动、控制点缩放、属性编辑和网格吸附等交互。
5. 掌握基于命令模式的撤销/重做，以及与校验服务、元件库服务的解耦接入。

---

## 三、实验原理

### 3.1 绘图与坐标变换

画布使用 QPainter 绘制网格、标尺、焊盘、钻孔、安装孔和丝印。封装模型位于 footprint-local 坐标系（mil，Y 向上），屏幕坐标 Y 向下，两者通过一个统一的 `QTransform` 互相转换，不在绘制函数里手工翻转 Y。缩放和平移只改这个变换矩阵；拾取时把屏幕像素容差换算成世界坐标距离，避免缩放到不同比例后点选手感不一致。

### 3.2 拾取与选择

画布按屏幕距离选取最近的对象，焊盘轮廓使用与模型一致的几何近似（圆、矩形、长圆、圆角矩形）。隐藏层上的焊盘不参与框选；框选预览矩形使用真实屏幕坐标，避免平移或缩放后框选范围漂移。选择集属于会话状态，保存在 `DocumentContext`，不写入封装文件。

### 3.3 命令模式与撤销

所有会改变文档的操作都封装成命令压入 `QUndoStack`。封装的命令取“修改前快照、修改后快照”，在 `ReplaceFootprintCommand` 内保存稳定的 `PadId`，因此拖动、属性面板修改、删除焊盘及其关联引脚都可以完整撤销/重做。新建或打开成功后替换文档并清空撤销栈；保存失败不覆盖旧文件。

### 3.4 服务注入与界面解耦

`MainWindow` 的构造函数显式接收 `ILibraryService`、`ILayerService`、`IValidationService`。面板只消费接口模型和发出请求信号（如 `padEditRequested`、`activeLayerRequested`），不直接改模型；保存前调用注入的校验服务，由 A 的原子写入落盘。实验一早期使用本地适配器兜底，C 的适配器完成后替换为 `ManufacturingValidationService`，非法钻孔、环宽、阻焊等问题会阻止保存并指出焊盘。

### 3.5 编辑模式与丝印层

工具栏按钮与画布编辑模式保持同步：新建/打开文档后回到选择模式，画布中按 `Esc` 回到选择模式时对应工具栏按钮也同步选中。丝印线、矩形、多边形在顶层铜为当前层时自动落到顶层丝印，底层铜对应底层丝印，避免“在铜层画丝印”的语义错误。

---

## 四、实验内容

1. 主窗口：菜单、工具栏、状态栏、左侧元件库、右侧属性与图层面板、中央画布。
2. QPainter 画布：网格、标尺、焊盘（圆/矩形/长圆/圆角矩形）、钻孔、安装孔、丝印线/弧/矩形/多边形/文本。
3. 交互：单击、多选、框选、拖动焊盘、控制点调整尺寸、删除、属性编辑、网格吸附。
4. 工具：添加焊盘、引脚、安装孔，交互绘制丝印线/矩形/多边形，对话框绘制圆弧和文本。
5. 撤销/重做：全部模型修改走命令对象。
6. 文件：新建/打开/保存 `.fp`，保存前调用校验服务；打开失败不替换当前文档。
7. 元件库面板：搜索过滤、刷新、从库打开、导入 `.fp`、删除确认。
8. 测试：命令、会话状态、坐标、事件与截图用例。

---

## 五、实验步骤

### 5.1 需求分析

- 从 PPT 提取：平台/SDK、按钮与绘图区、线/弧/矩形/多边形/文本、颜色线宽、复合图形与栅格对齐、焊盘/引脚属性、安装孔、库管理与保存载入。
- 从分工方案确认：A 负责模型/格式/库底层，B 负责 UI/画布/交互/撤销，C 负责校验/模板/库业务。
- 明确要求所有跨模块访问都经过服务接口，B 不直接依赖 C 的实现细节。

### 5.2 详细设计

- 画布只负责绘制和拾取，不写业务规则；DRC 规则归 C，模型归 A。
- 文档 `Document` 继承 `DocumentContext`，集中管理模型、选择、可见层、网格和撤销栈。
- 每个面板只发请求信号，由 `MainWindow` 构造完整快照命令后提交。
- 工具通过 `ITool`（`activate/deactivate/mousePress/mouseMove/keyPress/paintOverlay`）接入画布，为 C 的放置、布线、覆铜工具预留扩展点。

### 5.3 代码实现

| 步骤 | 文件 |
|---|---|
| 文档与命令框架 | `app/document_context.*`、`app/document.h`、`app/documents.cpp`、`app/commands.h` |
| 封装命令 | `feat_fp/basic_commands.*` |
| 主窗口与工具栏 | `app/main_window.*` |
| 面板控件 | `app/panels.*` |
| 服务接口与本地适配器 | `app/services.h`、`app/local_services.*` |
| 画布与工具接口 | `render/tool.h`、`render/canvas.*` |
| 测试 | `tests/tst_b.cpp` |

### 5.4 测试用例

`b_gui` 套件在 `QT_QPA_PLATFORM=offscreen` 下运行，与实验一界面/交互相关的用例：

| 用例 | 场景 | 预期 |
|---|---|---|
| `commandUndoRedo` | 焊盘新增/修改/删除命令 | 撤销重做后内容与稳定 ID 一致 |
| `snappingAndSessions` | 网格吸附与会话选择清理 | 吸附结果正确，非法选择被清理 |
| `editorModeTracksActions` | 画布模式与工具栏动作切换 | 双向同步，新建/打开后回选择模式 |
| `silkDrawingUsesSilkLayer` | 铜层为当前层时绘制丝印 | 自动落到对应丝印层 |
| `rubberBandRespectsVisibilityAndGeometry` | 隐藏层焊盘与框选 | 隐藏对象不被框选，预览框坐标正确 |
| `canvasRoundTripAndHitTest` | 世界/屏幕坐标往返与焊盘拾取 | 误差可接受，命中正确 |
| `mainWindowHasBWorkflow` | 主窗口关键控件 | 动作、库树、层树、属性应用按钮存在 |
| `screenshotsAreNonBlank` | 1280×800 窗口截图 | 图像非空且包含多种颜色 |
| `servicesDrivePanels` | 注入库/层服务驱动面板 | 面板使用注入服务而非内置数据 |
| `validationServiceReportsIssues` | 保存前校验 | 合法封装无 Error，非法结构报 Error |

实际测试命令：

```text
ctest --test-dir build --output-on-failure
```

结果：18 个套件全部通过，其中 `b_gui` 19 个业务用例通过（另有 `initTestCase` 入口）。

---

## 六、实验结果

截图由 `eda_gui --screenshot-lab1 docs/images/c-lab1` 在 Windows 原生平台生成，界面与交互均为本人负责的模块：

| 编号 | 内容 | 截图 |
|---|---|---|
| 图 1 | 封装编辑器主窗口：元件库、画布、属性面板、工具栏，DIP-8 模板打开后的 8 焊盘与丝印 | ![图 1 封装编辑器](images/c-lab1/01-dip8-template.png) |
| 图 2 | 选中 1 脚焊盘，属性面板滚动到焊盘字段后显示钻孔/阻焊扩展/安全间距并可直接修改 | ![图 2 焊盘属性](images/c-lab1/02-pad-properties.png) |
| 图 3 | 保存非法钻孔封装时，校验对话框阻止保存并定位到焊盘 1 | ![图 3 保存校验拦截](images/c-lab1/03-invalid-drill.png) |
| 图 4 | 保存 `.fp` 后重新载入，编辑器显示一致的封装 | ![图 4 保存后重载](images/c-lab1/04-save-reload.png) |

数据结果：

- 4 类焊盘形状、钻孔、安装孔、5 类丝印图元均能在画布绘制；封装模式下焊盘可选择、框选和拖动，丝印图元与安装孔只绘制不参与拾取。
- 命令撤销/重做、隐藏层框选、丝印层映射、编辑器模式同步用例通过。
- 单张截图命令 `eda_gui --screenshot <path>` 可在无窗口平台做基础自检；完整中文字体截图需 Windows 原生平台。

---

## 七、心得体会

**坐标变换要集中。** 最开始在几个绘制函数里各自处理 Y 翻转，结果标尺、拾取和框选预览三处的误差不一样。后来把所有模型/屏幕换算收进同一个 `QTransform`，拾取容差也通过它换算，问题才消失。框选预览尤其要注意用屏幕坐标，而不是拿世界坐标直接画。

**隐藏层和编辑状态要一起考虑。** 隐藏的焊盘如果还能被框选，用户会以为“看不见的东西被选中了”。把可见性检查放进框选判定后，选择结果才和画面一致。编辑器模式也是同理：画布按 `Esc` 退出绘图后，工具栏按钮还高亮着，状态就分叉了；把按钮和画布模式双向绑定后解决。

**撤销不能事后补。** 从第一个焊盘命令开始就用“前快照 + 后快照”，所有面板都只是发 `padEditRequested`，由窗口构造 `ReplaceFootprintCommand`。这样后来加属性编辑、拖动、删除引脚引用时都不用改撤销逻辑。也正因如此，保存失败的路径不会污染撤销栈。

**占位服务不能长期留在主路径。** C 的制造校验接入前，保存只做结构校验，非法钻孔也能落盘。改为注入 `ManufacturingValidationService` 后，保存被拦住并明确指出“焊盘 1”，界面只负责展示错误列表，规则仍只有一份来源。

---

## 八、AI 使用记录

| 日期 | 工具 | 提示词摘要 | 生成/修改内容 | 自己改了什么 | 如何验证 |
|---|---|---|---|---|---|
| 2026-11-16 | Claude Code | B 集成任务 B-1～B-9 | 移植 `a12cffd`、替换占位服务、层树/DRC/过孔/布线模式、截图入口 | 逐项核对服务角色、修类型与生命周期、逐张检查截图 | `ctest 18/18`，`b_gui` 19 用例 |
| 2026-12-27 | Claude Code | 补实验一截图与报告 | 复用 `--screenshot-lab1` 截图入口，填截图表 | 核对图注与真实界面 | `eda_gui --screenshot-lab1` 生成 4 张图 |

> 2026-11-02、11-09 的早期界面开发记录见仓库 B 的历史提交与旧版 `EDA-Shiyan-B-实验一/docs/B-test-plan.md`；当时的工具与提示词以 B 本人记录为准。详细记录见仓库 `docs/ai-log.md` 与 `docs/B-实现与验收.md`。

---

## 九、附录

- `app/document_context.h/.cpp`、`app/document.h`、`app/documents.cpp`、`app/commands.h`
- `app/main_window.h/.cpp`、`app/panels.h/.cpp`、`app/services.h`、`app/local_services.h/.cpp`
- `feat_fp/basic_commands.h/.cpp`
- `render/tool.h`、`render/canvas.h/.cpp`
- `tests/tst_b.cpp`
- `docs/B-实现与验收.md`
