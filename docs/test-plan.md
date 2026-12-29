# 测试计划

> 状态：v2.3，2026-12-29
> 负责人：C（执行主责），B 负责 GUI 测试与截图，A 负责 core/网表测试数据和构建验证
> 适用范围：根工程（实验一封装编辑器 + 实验二 PCB 编辑器）；覆盖 A/B/C 三人的 18 个 Qt Test 套件和手工集成路径

v2.0 相对 v1.0 的变化：按拍平后的根工程更新构建与测试命令、套件清单和用例数；补充 DRC/连通/覆铜/层组/网表/布局/服务适配用例；把 GUI 尚未提供的入口列为已知缺口，避免用例写成“无法执行”。

v2.1 相对 v2.0 的变化：PR #14 已于 2026-12-27 合并到 `integration/eda@7b63f2c`，把“PR #14 后可用”的标注改为现状；套件数更新为 272 个业务函数（`b_gui` 19、`c_layer_service` 11）；补充 `--screenshot-dir`、`--screenshot-lab1` 截图入口和实验一/二报告截图；修正构建脚本参数说明和 TC-04 层组步骤。

v2.2 相对 v2.1 的变化：新增 `--screenshot-cases` 截图入口并补齐 TC-01A、TC-03、TC-09、TC-10 的界面证据（`docs/images/c-cases/` 16 张）；TC-01B 复用 `c-lab1/01-dip8-template.png`；A 组两份报告重写并补截图；验收出口中的手工证据缺口清零（B 身份字段仍待本人填写）。

v2.3 相对 v2.2 的变化：补上界面与交互缺口——走线/过孔从起点焊盘继承网络（DRC 不再对正常布线误报）、`PlaceTool` 选中实例时只摆放选中实例、文件菜单新增“从模板新建”四项、库筛选同时匹配显示名与 ID、属性面板新增实例旋转/板面和覆铜网络/间距/优先级编辑；`b_gui` 增至 25 个业务函数、`c_layout_service` 增至 8，共 279 个业务测试函数；按仓库现有 7 张工作流截图与 16 张用例截图逐条校正各 TC 的证据口径。

---

## 1. 测试目标

1. 证明封装数据能“画出来、存下去、读回来、校验住”。
2. 证明板级对象能“导入网表、放置、布局、布线、覆铜、DRC、存读”。
3. 给两份实验报告留下可复现的截图和用例记录。
4. 守住已定决策：mil、稳定 ID、层组、文件格式、命令入栈前校验。

---

## 2. 环境与测试数据

| 项 | 值 |
|---|---|
| 系统 | Windows 11 |
| Qt | 6.11.1 MSVC 2022 x64（`D:/Qt/6.11.1/msvc2022_64`） |
| 编译器 | MSVC 19.44（v143） |
| 构建 | 根工程 CMake 3.21+、Ninja；主验证为 Release，Debug 可选 |
| 构建入口 | 手动原地构建见下方 cmake 流程；源码路径含中文时可用 `scripts\build.ps1 -QtRoot D:/Qt/6.11.1/msvc2022_64 -Toolchain MSVC`（脚本把源码复制到新的纯 ASCII `WorkRoot` 中构建和测试，产物不在仓库 `build` 目录）。手动构建前先执行 `vcvars64.bat`，并保证 Qt 6.11.1 `bin` 在 PATH |
| 单元测试 | `build/` 下 `ctest --test-dir build --output-on-failure`；测试进程也需要 Qt `bin` 在 PATH，否则会报 0xc0000135/127 |
| GUI 测试 | `b_gui`、`c_services` 由 CMake 设置 `QT_QPA_PLATFORM=offscreen`，可在无桌面环境运行 |
| 集成测试 | 运行 `eda_gui`，手工操作 + `--screenshot <path>` 单张截图、`--screenshot-dir <目录>` 生成 7 张实验二工作流截图、`--screenshot-lab1 <目录>` 生成 4 张实验一截图、`--screenshot-cases <目录>` 生成 16 张 TC-01A/03/09/10 用例截图；后三者需在 Windows 原生平台运行（`offscreen` 下中文字体显示为方框） |

手动流程（在已执行 `vcvars64.bat` 且 Qt `bin` 在 PATH 的会话里，产物在仓库 `build/`）：

```bat
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_PREFIX_PATH=D:/Qt/6.11.1/msvc2022_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

截图入口（在 Windows 原生桌面会话中运行）：

```bat
build\eda_gui.exe --screenshot docs\images\tc-xx.png
build\eda_gui.exe --screenshot-dir docs\images\b-workflow
build\eda_gui.exe --screenshot-lab1 docs\images\c-lab1
build\eda_gui.exe --screenshot-cases docs\images\c-cases
```

测试数据：

```text
封装：example（GUI 内置并写入库）；DIP-8_W7.62mm、DIP-16_W7.62mm、RAD-0.1、AXIAL-0.4（模板，由 `makeDip8Footprint` 等生成，供测试/夹具和 GUI“从模板新建”使用）
板框：示例板 2400 × 1400 mil 矩形（`emptyBoardTemplate()`）；GUI 没有板框创建/编辑工具；L 形板框只在测试里内存构造，没有 .brd 夹具
层：顶层铜、底层铜、顶层丝印、底层丝印、顶层阻焊、底层阻焊、板框（默认 3 组）
板文件：examples/board-demo.brd、examples/board-demo.net
网表（GUI 可复现，库中只有 example）：
  COMP U1 example
  COMP U2 example
  NET N001 U1.1 U2.2
网表（单元测试/夹具，覆盖多封装）：
  COMP U1 DIP-8
  COMP U2 DIP-8
  COMP U3 DIP-8
  COMP R1 AXIAL-0.4
  NET N001 U1.1 R1.1
  NET N002 U1.2 U2.1
  NET GND U1.8 U2.8 R1.2
```

---

## 3. 测试分层

| 层 | 范围 | 工具 | 频率 |
|---|---|---|---|
| 单元测试 | 封装规则/模板、板级校验、几何、DRC、连通、覆铜、网表、布局、布线、层组/层模型、服务适配 | Qt Test，`tests/`，18 个套件 | 每次改对应模块 |
| 集成测试 | 封装存读、库管理、层组、网表、布线、覆铜、DRC、存读 | `eda_gui` 手工 | 每周实验课前后 |
| 回归测试 | 修过的 bug + 受影响用例 | Qt Test + 手工 | 每次修复后 |

---

## 4. 单元测试清单

下表按当前分支 `fix/final-gaps-2`（基于 `main@cc536e3`，2026-12-29 完善）统计：**18 个套件、279 个业务测试函数**（另有 `b_gui` 的 `initTestCase` 1 个入口）。相对 v2.2，`b_gui` 由 19 增至 25、`c_layout_service` 由 7 增至 8；其余套件计数不变。

| ctest 名称 | 测试文件 | 用例数 | 负责人 | 覆盖点 |
|---|---|---:|---|---|
| `core` | `tests/tst_core.cpp` | 11 | A | 稳定 ID、文件/库损坏、round-trip、原子保存、板模型/网表/几何/存储 |
| `b_gui` | `tests/tst_b.cpp` | 25 | B | 命令撤销、吸附、画布命中、面板联动、截图非空、网表导入、层树增删改、DRC/连通定位、过孔/布线模式、网络继承、选中摆放、模板入口、库筛选、实例/覆铜属性编辑 |
| `c_services` | `tests/tst_c_services.cpp` | 6 | C | 封装/板级校验适配、`FootprintResolver`、层树角色、DRC 列表映射（实现为 `app/c_services.*`） |
| `c_board` | `tests/tst_board.cpp` | 39 | A | Board 结构、EDA-BRD 读写、底面变换、引用与几何 |
| `c_geometry` | `tests/tst_geometry.cpp` | 21 | A | 线段/多边形距离、包围盒、轮廓 |
| `footprint_validation` | `tests/tst_footprint_validation.cpp` | 15 | C | 钻孔、环宽、阻焊、间距、引脚/焊盘引用、安装孔、丝印线宽 |
| `footprint_templates` | `tests/tst_footprint_templates.cpp` | 7 | C | 四个标准模板生成、制造校验、文件往返 |
| `c_board_validation` | `tests/tst_board_validation.cpp` | 19 | C | 板级结构/引用、标准层、层组/层顺序、越界、走线/过孔/覆铜规则 |
| `c_connectivity` | `tests/tst_connectivity.cpp` | 15 | C | 同层铜体接触、过孔跨层、THT/SMD 层、短路/断开 |
| `c_copper_pour` | `tests/tst_copper_pour.cpp` | 15 | C | 覆铜创建/删除/编辑/字段校验/失败原子性 |
| `c_pad_geometry` | `tests/tst_pad_geometry.cpp` | 11 | C | 焊盘轮廓、板级变换、距离、封装/实例包围盒 |
| `c_drc` | `tests/tst_drc.cpp` | 26 | C | 九类间距 + 板边、同网/异层过滤、对象定位 |
| `c_netlist_service` | `tests/tst_netlist_service.cpp` | 10 | C | COMP/NET 解析、封装解析、实例/网络生成、错误路径 |
| `c_grid_layout` | `tests/tst_grid_layout.cpp` | 17 | C | 空输入、居中、刚好铺满、变尺寸、凹形板框、失败不留半成品 |
| `c_orthogonal_router` | `tests/tst_orthogonal_router.cpp` | 18 | C | HV/VH/Z_H/Z_V、mid 越界、NaN/Inf、非法枚举、正交性、去重 |
| `c_layout_service` | `tests/tst_layout_service.cpp` | 8 | C | `gridLayout` → `Instance.pos`、旋转/底面、凹形板框、按 `instanceIndices` 只摆放选中实例 |
| `c_layer_service` | `tests/tst_layer_service.cpp` | 11 | C | 默认 7 层/3 组、增删改、组改名、标准层保护、颜色/`stackOrder` |
| `c_layer_model` | `tests/tst_layer_model.cpp` | 5 | C | 层树两级结构、角色、颜色、顺序 |

执行：

```bat
ctest --test-dir build --output-on-failure
```

通过标准：`ctest 18/18` 套件通过、0 失败；失败时保存完整输出，不截断。GUI 套件若在无桌面环境失败，先确认 `QT_QPA_PLATFORM=offscreen` 已生效，再判断是否为真实回归。

---

## 5. 集成与手工用例

### 5.0 GUI 能力现状（执行前先看）

本节按当前分支 `fix/final-gaps-2`（基于 `main@cc536e3`，2026-12-29 完善）的界面写。自动摆放、四种正交走线模式、过孔工具、覆铜、层组增删改、DRC/连通面板、批量截图入口、模板新建、实例/覆铜属性编辑均已在当前分支。

| 能力 | 状态 |
|---|---|
| 封装：新建/打开/模板新建（DIP-8、DIP-16、RAD-0.1、AXIAL-0.4）/示例、线/弧/矩形/多边形/文字、焊盘/引脚/安装孔、焊盘属性编辑、保存 .fp、库搜索（显示名或 ID）/导入/删除 | 已有 |
| 板：打开示例、导入网表、自动摆放（未选中时排全部，选中实例时只排选中实例）、HV/VH/Z_H/Z_V 正交走线、布线会话内放孔换层、独立过孔工具、覆铜（创建默认未分配网络、10 mil、优先级 0）、层组/层增删改、DRC/连通面板及对象定位、保存/重载 | 已有 |
| 板级对象属性：实例旋转/板面，覆铜网络/间距/优先级（在属性面板选中对象后编辑，经撤销命令提交） | 已有 |
| 走线/过孔 net 标签 | 起点在焊盘、已有走线/过孔上时自动继承其网络；起点不在任何带网络对象上时保持未分配 |
| 截图入口：`--screenshot`、`--screenshot-dir`（7 张工作流）、`--screenshot-lab1`（4 张实验一）、`--screenshot-cases`（16 张 TC 证据） | 已有 |
| 板模式放置安装孔 | **无工具**，板模型也没有安装孔/禁布区 |
| 丝印线宽打开后修改、安装孔属性字段编辑 | **无 GUI 入口**（丝印线宽仅创建时设定；安装孔添加使用默认 125 mil / 非金属化 / 禁布 50 mil） |
| 覆铜顶点编辑、板框创建/编辑、自动布线 | **未实现**（自动布线为加分项，报告里只写算法理解；板框仅示例矩形 2400×1400） |

因此下面标“自动化覆盖”的用例不要求在界面上强行执行；标“手工”的用例必须留下截图。

### TC-01A 五种图元从零绘制并往返

- **前置**：库为空；封装编辑器可用；栅格 10 mil，吸附开启。
- **步骤**：
  1. 新建空封装；
  2. 用丝印线工具画一条 10 mil 线；
  3. 用圆弧工具画一段 180° 弧；
  4. 用矩形工具画本体轮廓；
  5. 用多边形工具画一个闭合三角形；
  6. 用文本工具写 `TEST`，高度 50 mil；
  7. 放 2 个焊盘和 2 个引脚，引脚分别引用两个焊盘；
  8. 保存为 `.fp` 文件，再通过库面板的“导入”把该文件加入库；
  9. 关闭后重新打开该文件。
- **预期**：五种图元都存在且位置正确；栅格吸附生效；2 个 `PadId`、2 个 `Pin.padId` 引用完整；无校验错误。**丝印线宽在 GUI 中只能在创建时设定，打开后没有改线宽入口**，线宽保持由 `tst_core` 的文件往返覆盖。
- **自动化执行**：`eda_gui --screenshot-cases docs/images/c-cases` 构造 `tc01a_demo`（线、弧、矩形、多边形、文本五种丝印 + 2 焊盘/引脚）装入编辑器，再走真实保存、`importFile` 导入库和 `loadFootprint` 重载路径；未逐笔模拟鼠标绘制，吸附行为由 `b_gui` 的 `snappingAndSessions` 覆盖。
- **证据**：`tc-01a-primitives.png`（五种图元 + 焊盘/引脚）、`tc-01a-pad-properties.png`（焊盘属性面板）、`tc-01a-library-imported.png`（导入后库列表）、`tc-01a-reloaded.png`（重载后）、`tc-01a-fp-header.png`（`EDA-FP 1` 文件头）、`tc-01a-silk-10.png`/`tc-01a-silk-15.png`（线宽 10/15 mil）。
- **关联**：`validateFootprint`、`core/footprint_io`、B 的绘图工具、C 的保存闸门。

### TC-01B DIP-8 模板往返

- **前置**：`makeDip8Footprint()` 生成 DIP-8；GUI 可通过“文件 → 从模板新建 → DIP-8 模板”进入（另有 DIP-16、RAD-0.1、AXIAL-0.4 三项）。
- **步骤（自动化覆盖）**：
  1. 运行 `footprint_templates` 套件，确认 8 个焊盘、8 个引脚、丝印矩形、1 脚方形焊盘；
  2. 保存到临时库并重载；
  3. 逐项对比坐标、钻孔、阻焊、间距、丝印。
- **预期**：8 个 `PadId` 稳定；坐标与 `footprint-spec.md` 一致；重载后无差异；无校验错误。
- **证据**：`docs/images/c-lab1/01-dip8-template.png`（`--screenshot-lab1` 把 DIP-8 模板装入封装编辑器）+ 套件 `footprint_templates`、`b_gui` 的 `templatesHaveGuiEntry` 输出；菜单动作对象名为 `templateDip8Action`/`templateDip16Action`/`templateRadAction`/`templateAxialAction`。
- **关联**：`FootprintTemplates`、`validateFootprint`、`core/footprint_io`。

### TC-02 非法钻孔被拦截

- **前置**：示例封装已保存为 `.fp` 并导入库；记录原文件大小和修改时间。
- **步骤**：
  1. 选中 1 脚焊盘，在属性面板把钻孔改成 3 mil（低于 7.874）；
  2. 保存；
  3. 再把钻孔改成 300 mil（高于 236.220）；
  4. 保存。
- **预期**：两次都阻止落盘；提示定位到对应焊盘；磁盘上原文件不被截断或覆盖。
- **证据**：`docs/images/c-lab1/03-invalid-drill.png`（钻孔改为非法值后保存被制造校验拦截的真实对话框）+ 套件 `footprint_validation`、`core` 的 `atomicSave` 原子保存用例（覆盖失败保存后原文件内容不被覆盖/截断）；未另存属性对话框截图，也未单独断言文件修改时间。
- **关联**：`kMinDrillMil`/`kMaxDrillMil`、`validateFootprint`、保存闸门。

### TC-03 库增删查

- **前置**：库中至少两个封装（内置 `example` + 手工导入的一个）。
- **步骤**：
  1. 在库面板输入筛选词，确认列表按封装显示名或 ID 过滤（不区分大小写）；
  2. 用封装编辑器新建一个封装，保存为 `.fp`；
  3. 在库面板点“导入”，选择该 `.fp`，列表出现新条目；
  4. 删除一个封装，取消一次，再确认删除；
  5. 再次筛选已删除的条目。
- **预期**：筛选结果正确；取消删除不改变库；确认删除后列表和索引同步；再次筛选为空。
- **自动化执行**：`eda_gui --screenshot-cases` 在独立临时库上运行，直接调用库服务 `save`/`importFile` 添加 `tc03_demo`、调用 `deleteLibraryFootprint` 触发真实确认弹窗并分别点“否/是”；筛选文字通过库面板筛选框输入，未走“导入”文件选择对话框和树选中删除按钮。筛选同时匹配显示名与 ID 由 `b_gui` 的 `libraryFilterMatchesId` 覆盖。
- **证据**：`tc-03-library-filter.png`（筛选 `TC` 只显示 `TC-03 库演示`）、`tc-03-library-import.png`（导入后列表）、`tc-03-delete-cancel.png`（确认框，取消）、`tc-03-library-after-cancel.png`（取消后仍在）、`tc-03-delete-confirm.png`（确认删除）、`tc-03-library-deleted.png`（删除后筛选为空）。
- **关联**：`LocalLibraryService`、`ILibraryService`、`EDA-LIB 1`。GUI 没有“保存到库”，入库统一走“导入 `.fp`”。

### TC-04 层组与激活层

- **前置**：打开 PCB 示例；默认 3 组/7 层（Top/Bottom/Mechanical）。标准组 Top/Bottom/Mechanical 受保护，不能改名或删除；组编辑用新增的非标准组验证。
- **步骤**：
  1. 新增一个层组 `Aux`（`stackOrder=3`），再改名为 `Aux2`；
  2. 调整组间 `stackOrder`（例如把 `Aux2` 移到 Bottom 之前）；
  3. 向 `Aux2` 添加一层、改该层颜色，并调整组内层顺序；
  4. 切换底层铜为激活层，画一条走线；
  5. 隐藏底层铜，再显示；
  6. 切换顶层铜为激活层，再画一条；
  7. 保存并重载。
- **预期**：新增组/层的名称、组间顺序、组内顺序、颜色在重载后不变；标准组保护生效；第一条走线 `layer=1`，第二条 `layer=0`；隐藏/显示只影响显示，不改模型；面板与画布状态一致；每次层操作可一次撤销。
- **证据**：`docs/images/b-workflow/01-layer-tree.png`（初始两级层树与 PCB 示例）、`07-save-reload.png`（保存重载后的板与层组/层状态）+ 套件 `b_gui` 的 `layerTreeSupportsGroupAndLayerEditing`（新增/改名/排序/颜色/增删层/一次撤销）、`c_layer_service`、`c_layer_model`；未另存“调整前后对照/两条走线属性”截图；跨层走线见 TC-06 的 `05-copper-pour.png`，界面不提供走线属性编辑，层操作与撤销由套件覆盖。
- **关联**：`LayerService`、`LayerModelService`、`DocumentContext`、`CanvasWidget`、EDA-BRD 的 `group` 记录。

### TC-05 网表导入与异常

- **前置**：库中有 `example` 封装；板为空。
- **步骤**：
  1. 导入正常网表（U1、U2），确认实例和网络列表；
  2. 导入含未知 `refdes`/缺封装的网表；
  3. 导入引用不存在引脚的网表，例如 `NET N003 U1.9 U2.1`；
  4. 导入重复 `refdes` 的网表。
- **预期**：
  - 正常网表：2 个实例、1 个网络，列表完整；
  - 解析阶段错误（未声明元件、重复 `refdes`、引脚已分配给网络等）带“第 N 行”；
  - 封装解析阶段错误（无法加载封装、`U1.9` 这种找不到的焊盘）只给对象名，不带行号；两种情况都中止导入，板保持原状。
- **证据**：`docs/images/b-workflow/02-netlist-connectivity.png`（正常导入后实例与连通列表）+ 套件 `b_gui` 的 `netlistImportBuildsBoard`、`netlistImportRejectsIncompatibleFootprintReplacement`，以及 `c_netlist_service`/`core` 的错误行号与回滚用例；未另存两种错误提示对话框截图，错误路径以套件输出为准。
- **关联**：`loadNetlist`/`resolveNetlistPins`（A）、`MainWindow::importNetlistFile`（B）、`NetlistService` 与板级校验（C）。

### TC-06 L/Z 布线与连通

- **前置**：打开 PCB 示例并导入网表；两个实例已放置；N001 连接两个引脚；确认两个铜层可见。
- **步骤**：
  1. 用 HV L 形从一个引脚连到另一个引脚；
  2. 撤销，再用 Z_V/Z_H 形重连；
  3. 在已布 N001 走线附近加一条未分配网络的冲突走线（最小间距 4.5 mil，小于 7.874 mil 要求），按 F8 检查 DRC（`06-drc-results.png` 即此场景）；
  4. 从顶层画走线 → 按 `V` 放 via1 到底层 → 底层一段走线 → 放 via2 回顶层 → 回车完成，按 F9 检查连通。
- **预期**：L/Z 路径严格正交；同网连通状态变“已连”（`b-workflow/05` 即顶层 + 过孔 + 底层的跨层连通）；异网间距不足被 DRC 列表列出并可双击定位；两个 via 分别连接 from/to 层，单个 via 不会让网络假连通；整条会话一次撤销。起点位于焊盘或已有走线/过孔上时，`RouteTool`/`ViaTool` 生成的走线、过孔继承该网络（`render/board_tools.cpp` 的 `netAtPoint`），因此 `06-drc-results.png` 中仅剩 1 条故意加入的 `TRACK_TRACK_CLEARANCE`（4.500 mil / 要求 7.874 mil）；起点不在任何带网络对象上时仍为未分配网络，由 `b_gui` 的 `routeToolAssignsPadNet`/`viaToolAssignsPadNet` 覆盖继承路径。
- **证据**：`docs/images/b-workflow/04-z-route.png`（Z_V 预览）、`05-copper-pour.png`（跨层布线后连通通过）、`06-drc-results.png`（DRC 列表，1 条故意违规）；套件 `b_gui`、`c_orthogonal_router`、`c_connectivity`、`c_drc`。
- **关联**：`orthogonalPath`、`RouteTool`、`via`/`connectivity`、`drc`。

### TC-07 覆铜与避让

- **前置**：底层有 GND 网络；板框内有一块空白区。GUI 的覆铜工具创建时只传层和多边形（网络为空、间距 10 mil、优先级 0）；创建后选中覆铜可在属性面板修改网络/间距/优先级（网络须已存在于板网络表，经 `CopperPourService` 校验并作为一条撤销命令提交）。
- **步骤**：
  1. 在底层画闭合覆铜（未分配网络、默认 10 mil）；
  2. 画一条异网走线靠近覆铜，按 F8 检查 DRC；
  3. 选中覆铜，删除，再重建；
  4. 用测试夹具调用 `CopperPourService::add` 指定 GND 和 10 mil，再画同网走线进入覆铜（自动化覆盖）。
- **预期**：GUI 能创建/删除未分配网络的覆铜并在属性面板编辑网络/间距/优先级；异网靠近由 `c_drc` 判定；同网接入和间距保持由 `c_copper_pour` 判定；覆铜顶点编辑未实现，本用例不覆盖。
- **证据**：`docs/images/b-workflow/05-copper-pour.png`（覆铜区创建）+ 套件 `c_copper_pour`、`c_drc`、`b_gui` 的 `propertyPanelEditsInstanceAndPour`（覆铜网络/间距/优先级编辑与撤销）输出；未另存“删除后重建”第二张截图；服务层删除与重建由 `c_copper_pour` 覆盖，GUI 删除按钮未另设自动化用例。
- **关联**：`PourTool`、`CopperPourService`、`drc`。

### TC-08 板文件保存与重载

- **前置**：板上至少有 2 个实例、2 条走线、1 个 via、1 块覆铜、1 个矩形板框。实例 `side`/旋转可在属性面板选中实例后编辑（`applyInstanceProperties`，经撤销命令提交）；`exampleBoard()` 的 U2 已经是 `side=bottom`、180°，直接用它作为底面样本；仓库也没有 L 形 `.brd` 夹具，多边形板框只能由测试内存构造。
- **步骤**：
  1. 打开 PCB 示例，确认 U2 是底面实例；
  2. 保存 `.brd`；
  3. 关闭，重新打开；
  4. 对比实例 `refdes`、位置、旋转、side；
  5. 对比走线/过孔/覆铜的 ID、层、网络、点列；
  6. 对比层组、颜色、`stackOrder`；
  7. 多边形/凹形板框由 `tst_board`、`tst_layout_service` 的内存用例覆盖，不要求界面创建。
- **预期**：全部一致；ID 不变；底面实例镜像正确；层组顺序不变；文件头为 `EDA-BRD 1`，单位 `mil`。GUI 只有矩形板框（示例板 2400×1400），不把 L 形夹具写成现有文件。
- **证据**：`docs/images/b-workflow/07-save-reload.png`（保存并重载后的界面，含底面实例 U2）+ 套件 `core`/`c_board` 的 EDA-BRD round-trip 与文件头用例、`b_gui` 的 `boardFileRoundTrip`/`propertyPanelEditsInstanceAndPour`；未另存“保存前后对比/文件头文本”截图，字段一致性以套件输出为准。
- **关联**：`core/board_io`、`Document::save/load`、`validateOutline`。

### TC-09 多元件网格布局

- **前置**：导入 4 个 `example` 封装的实例，板框 2400×1400 mil。
- **步骤**：
  1. 未选中任何对象时执行“自动摆放”重排板上全部实例；先选中若干实例时只重排选中实例，其余实例保持原位（`InstanceLayoutOptions::instanceIndices`，`b_gui` 的 `placeToolRespectsSelection` 覆盖）；
  2. 检查包围盒是否重叠、是否越界；
  3. 撤销，确认恢复原位。
- **预期**：4 个实例不重叠、全部在板框内、按行优先排列；撤销恢复原坐标。
- **证据**：`tc-09-layout-before.png`（4 个实例重叠）、`tc-09-layout-after.png`（2×2 网格、不越出 2400×1400 板框）；状态栏提示。板模式属性面板显示层/实例/走线数量摘要；选中实例时显示位号、旋转与板面属性，不显示实例坐标。
- **关联**：`gridLayout`、`layoutInstances`、`PlaceTool`、`ReplaceBoardCommand`。

### TC-10 安装孔与禁布区

- **前置**：封装模式可放置安装孔；板框由示例板提供（2400×1400 mil）。
- **步骤（封装模式 + 自动化）**：
  1. 在封装模式放置安装孔，钻孔 125 mil，金属化关闭，禁布区 50 mil；
  2. 保存封装并重载，确认字段不变；
  3. 安装孔的越界和间距规则由 `footprint_validation`/`c_pad_geometry` 覆盖。
- **预期**：安装孔完整落在封装包围盒内；重载后钻孔、金属化、禁布区不变。**板模型没有安装孔和禁布区，`board_validation`/`drc` 也没有 keepout 规则**，因此本用例不声称板级禁布区已实现。当前属性面板没有安装孔字段编辑入口，添加动作使用默认值 125 mil / 非金属化 / 禁布 50 mil，字段值由套件覆盖；板模式属性面板新增的实例/覆铜属性组与安装孔无关。
- **证据**：`docs/images/c-cases/tc-10-mounting-hole.png`（封装模式画布显示安装孔外环、钻孔和禁布虚线圈）+ 套件输出。
- **关联**：`MountingHole`、`validateFootprint`、`instanceBounds`。

---

## 6. 失败路径与边界

| 场景 | 预期 | 验证层 |
|---|---|---|
| 板框内放不下网格 | 返回失败，实例保持原位，不产生半成品布局 | `c_grid_layout`/`c_layout_service` |
| 走线起点或终点在板框外 | 拒绝落点或 DRC 提示 | GUI/`c_drc` |
| via 的 from/to 相同或非铜层 | 拒绝创建 | `c_board`/`c_board_validation`/`b_gui`（ViaTool 只连两个可见铜层） |
| 覆铜多边形自交 | 拒绝创建，提示重画 | `c_copper_pour`/GUI |
| 保存时磁盘只读/路径不存在 | `QSaveFile::commit()` 失败，原文件不变，提示错误 | `core`/手工 |
| 载入未知版本 | 拒绝载入，提示版本号，不尝试猜测 | `c_board` |
| 载入重复 ID | 拒绝载入，报行号 | `c_board` |
| 撤销栈为空时撤销 | 无操作，不崩溃 | `b_gui`/手工 |

---

## 7. 缺陷记录与回归

每条缺陷记录：

| 字段 | 内容 |
|---|---|
| ID | BUG-YYYYMMDD-NN |
| 用例 | TC-xx / UT-xx |
| 现象 | 实际结果 |
| 期望 | 预期结果 |
| 严重度 | 阻断 / 严重 / 一般 / 提示 |
| 根因 | 一句话 |
| 修复 | 文件 + 函数 |
| 回归 | 重跑的用例列表 + 结果 |

修复后至少重跑：对应套件、受影响的 TC、TC-08 存读。阻断级缺陷未清零不进入演示。

---

## 8. 验收出口

必须全部满足：

1. `ctest 18/18` 套件通过，0 失败；当前分支为 18 个套件、279 个业务测试函数（另有 `b_gui` 1 个 `initTestCase` 入口）。
2. 手工用例证据：TC-01A、TC-03、TC-09、TC-10 由 `docs/images/c-cases/` 16 张用例截图覆盖；TC-01B、TC-02 与实验一其余场景由 `docs/images/c-lab1/` 4 张覆盖；TC-04、TC-05、TC-06、TC-07、TC-08 由 `docs/images/b-workflow/` 7 张工作流截图 + 各 TC 所列套件输出覆盖；各 TC 的“证据”行已按仓库现有截图逐条对齐，不声称不存在的截图。
3. Release 构建一次，无新增警告；Debug 可选。
4. 保存/载入 round-trip 无字段丢失。
5. 报告截图：A 两份报告（`a-lab1`/`a-lab2` 各 2 张 + 复用 1 张）、C 两份报告（`c-lab1` 4 张、`b-workflow` 7 张）、B 两份报告（复用 4 + 7 张）均已补齐；A、B 报告的身份信息待本人填写。
6. 已知缺陷清单里没有“阻断/严重”未修复项。

时间不足时的保底顺序：TC-01A → TC-02 → TC-03 → TC-08 → TC-06 → TC-05 → TC-04 → TC-09 → TC-07 → TC-10。TC-07 和 TC-10 可以降级为“一张截图 + 套件输出 + 说明”，但不能完全无证据。

---

## 9. 需求追溯

| PPT 要求 | 用例 | 证据 |
|---|---|---|
| 实验一 UI、按钮、绘图区 | TC-01A | `c-lab1/01-dip8-template.png`、`c-cases/tc-01a-primitives.png` |
| 线/弧/矩形/多边形/文本 | TC-01A | `c-cases/tc-01a-primitives.png`（五种图元同框） |
| 复合图形构成封装、栅格对齐 | TC-01A | 组合图元见 `tc-01a-primitives.png`；吸附由 `b_gui` 的 `snappingAndSessions` 覆盖 |
| 焊盘/引脚：形状、钻孔、阻焊、间距 | TC-01A、TC-02 | `c-cases/tc-01a-pad-properties.png`、`c-lab1/02-pad-properties.png`、`c-lab1/03-invalid-drill.png` |
| 引脚/过孔工具 | TC-01A、TC-06 | `c-cases/tc-01a-primitives.png`（2 焊盘 + 2 引脚）；via 链见 `b-workflow/05-copper-pour.png` 与 `b_gui` |
| 安装孔 | TC-10 | `c-cases/tc-10-mounting-hole.png` + 套件输出（板级禁布区未实现） |
| 丝印线宽 | TC-01A | `c-cases/tc-01a-silk-10.png`/`tc-01a-silk-15.png`（线宽 10/15 mil）；打开后可读不可改，往返保持由 `tst_core` 覆盖 |
| 封装保存/载入、库管理 | TC-01A、TC-03 | 重载对比、库面板（筛选支持显示名与 ID）；模板新建入口见 TC-01B |
| 工业标准封装 | 规格表 | `footprint-spec.md` |
| 层组管理 | TC-04 | `b-workflow/01-layer-tree.png`（层组树）+ `b_gui`/`c_layer_service` |
| 板框 | TC-08、TC-09 | 矩形板框（2400×1400）；多边形/凹形板框由内存用例覆盖 |
| 组织元件、走线、过孔 | TC-06、TC-08 | 板文件对比 |
| 多元件简单布局 | TC-09 | `c-cases/tc-09-layout-before.png`、`tc-09-layout-after.png` |
| 引脚电气连接 | TC-05、TC-06 | 网表 + 连通状态 |
| 覆铜绘制与管理 | TC-07 | `b-workflow/05-copper-pour.png` + `c_copper_pour` 输出；属性面板可编辑网络/间距/优先级 |
| 覆铜避让 | TC-07 | `b-workflow/06-drc-results.png`（DRC 列表）；覆铜网络/间距由 `c_copper_pour`/`c_drc` 覆盖 |
| 保存/载入 | TC-08 | 重载对比 |
| 手动布线、理解自动布线 | TC-06 | L/Z 截图 + 报告算法说明；一键自动布线未实现 |

---

## 10. 执行记录

每次实验课前后填一行：

| 日期 | 执行人 | 用例 | 结果 | 证据位置 | 备注 |
|---|---|---|---|---|---|
| 2026-11-16 | A | `ctest`（MSVC，`integration/eda@caf516b`） | 18/18 套件通过，4.74 s | `docs/verification.md` | 新增 `c_services` 套件 |
| 2026-11-16 | C | `ctest`（B 集成分支 rebase 到 `795a633`） | 18/18 套件通过 | PR #14 | 含 B 扩展后的 `b_gui`，合并前基线 |
| 2026-12-05 | C | 文档与套件核对 | 本文更新为 v2.0 | 本文 | 按当前根工程重写路径/清单，未改代码 |
| 2026-12-27 | C | PR #14 审核与合并；截图与报告收尾 | MSVC 构建 18/18，272 个业务函数；7 + 4 张截图重新生成 | `docs/images/b-workflow/`、`docs/images/c-lab1/`、`docs/report-lab*-{B,C}.md` | PR #14 合并到 `integration/eda@7b63f2c`；本文更新为 v2.1 |
| 2026-12-29 | C | 新增 `--screenshot-cases`；补 TC-01A/03/09/10 截图；重写 A 两份报告并补截图 | 16 张用例截图；A 报告 2+2 张证据图；`ctest` 18/18 | `docs/images/c-cases/`、`docs/images/a-lab1/`、`docs/images/a-lab2/`、`docs/report-lab{1,2}-A.md` | 本文更新为 v2.2，验收出口手工证据补齐 |
| 2026-12-29 | C | 完善文档与代码缺口：网络继承、选中摆放、模板菜单、库筛选、实例/覆铜属性编辑；校正 TC 证据口径 | MSVC Release 构建 0 警告，`ctest` 18/18，279 个业务函数；重新生成 `b-workflow/06-drc-results.png` 与 16 张 `c-cases` 截图 | `docs/images/b-workflow/`、`docs/images/c-cases/`、`docs/verification.md` | 本文更新为 v2.3 |

截图命名：实验二工作流截图为 `docs/images/b-workflow/01-layer-tree.png` 到 `07-save-reload.png`（`--screenshot-dir` 生成）；实验一截图为 `docs/images/c-lab1/01-dip8-template.png` 到 `04-save-reload.png`（`--screenshot-lab1` 生成）；TC 用例截图为 `docs/images/c-cases/tc-*.png`（`--screenshot-cases` 生成）；A 报告证据图为 `docs/images/a-lab1/`、`docs/images/a-lab2/`（由 `eda_core_demo`/`eda_board_demo` 实际输出与样例文件渲染）。三套自动截图需在 Windows 原生平台运行，`offscreen` 下中文显示为方框。
