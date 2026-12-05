# 测试计划

> 状态：v2.0，2026-12-05
> 负责人：C（执行主责），B 负责 GUI 测试与截图，A 负责 core/网表测试数据和构建验证
> 适用范围：根工程（实验一封装编辑器 + 实验二 PCB 编辑器）；覆盖 A/B/C 三人的 18 个 Qt Test 套件和手工集成路径

v2.0 相对 v1.0 的变化：按拍平后的根工程更新构建与测试命令、套件清单和用例数；补充 DRC/连通/覆铜/层组/网表/布局/服务适配用例；把 GUI 尚未提供的入口列为已知缺口，避免用例写成“无法执行”。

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
| 构建入口 | `scripts/build.ps1 -Toolchain MSVC`（脚本内处理 vcvars64、Qt 和 Ninja）；手动构建前先执行 `vcvars64.bat`，并保证 Qt 6.11.1 `bin` 在 PATH |
| 单元测试 | `build/` 下 `ctest --test-dir build --output-on-failure`；测试进程也需要 Qt `bin` 在 PATH，否则会报 0xc0000135/127 |
| GUI 测试 | `b_gui`、`c_services` 由 CMake 设置 `QT_QPA_PLATFORM=offscreen`，可在无桌面环境运行 |
| 集成测试 | 运行 `eda_gui`，手工操作 + `--screenshot <path>` 单张截图；B 的集成分支（PR #14）合并后提供 `--screenshot-dir <目录>`，一次生成 7 张工作流截图 |

从零构建并测试：

```bat
scripts\build.ps1 -Toolchain MSVC
```

等价的手动流程（在已执行 `vcvars64.bat` 且 Qt `bin` 在 PATH 的会话里）：

```bat
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_PREFIX_PATH=D:/Qt/6.11.1/msvc2022_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

截图（单张；B 的 PR #14 合并后可用 `--screenshot-dir` 批量生成工作流截图）：

```bat
build\eda_gui.exe --screenshot docs\images\tc-xx.png
```

测试数据：

```text
封装：example（GUI 内置并写入库）；DIP-8_W7.62mm、DIP-16_W7.62mm、RAD-0.1、AXIAL-0.4（模板，由 makeDip8Footprint 等生成，供测试/夹具使用）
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

下表按 `integration/eda@795a633` 统计：**18 个套件、265 个测试入口**（264 个业务函数 + `b_gui` 的 `initTestCase`）。B 的 PR #14 合并后 `b_gui` 由 12 增至 19、`c_layer_service` 由 10 增至 11，业务函数总数为 272，需重跑并更新本节。注意 `c_services` 是 ctest 名称，integration 上的源文件仍叫 `app/manufacturing_services.*`。

| ctest 名称 | 测试文件 | 用例数 | 负责人 | 覆盖点 |
|---|---|---:|---|---|
| `core` | `tests/tst_core.cpp` | 11 | A | 稳定 ID、文件/库损坏、round-trip、原子保存、板模型/网表/几何/存储 |
| `b_gui` | `tests/tst_b.cpp` | 12 | B | 命令撤销、吸附、画布命中、面板联动、截图非空、网表导入 |
| `c_services` | `tests/tst_c_services.cpp` | 6 | C | 封装/板级校验适配、`FootprintResolver`、层平铺/树角色、DRC 列表映射（当前实现为 `app/manufacturing_services`，PR #14 改名 `app/c_services`） |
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
| `c_layout_service` | `tests/tst_layout_service.cpp` | 7 | C | `gridLayout` → `Instance.pos`、旋转/底面、凹形板框 |
| `c_layer_service` | `tests/tst_layer_service.cpp` | 10 | C | 默认 7 层/3 组、增删改、标准层保护、颜色/`stackOrder` |
| `c_layer_model` | `tests/tst_layer_model.cpp` | 5 | C | 层树两级结构、角色、颜色、顺序 |

执行：

```bat
ctest --test-dir build --output-on-failure
```

通过标准：`ctest 18/18` 套件通过、0 失败；失败时保存完整输出，不截断。GUI 套件若在无桌面环境失败，先确认 `QT_QPA_PLATFORM=offscreen` 已生效，再判断是否为真实回归。

---

## 5. 集成与手工用例

### 5.0 GUI 能力现状（执行前先看）

本节按 B 的集成分支合并后的界面写。当前 `integration/eda` 已有自动摆放、HV 正交走线、覆铜和只读层树；**Z/VH 布线模式、过孔工具、层组增删改、DRC/连通面板、`--screenshot-dir` 和 7 张工作流截图来自 B 的 PR #14**。PR 合并前，TC-04 的组编辑、TC-06 的 Z/过孔/DRC/连通、TC-07 的网络/间距、TC-08 的底面实例编辑都只按套件输出执行。

| 能力 | 状态 |
|---|---|
| 封装：新建/打开/示例、线/弧/矩形/多边形/文字、焊盘/引脚/安装孔、焊盘属性编辑、保存 .fp、库搜索/导入/删除 | 已有 |
| 板：打开示例、导入网表、自动摆放、HV 正交走线、覆铜（未分配网络、默认 10 mil）、保存/重载 | 已有 |
| Z/VH 布线模式、过孔工具、层组增删改、DRC/连通面板、批量工作流截图 | B 的 PR #14 合并后可用 |
| 从模板新建 DIP-8/RAD/AXIAL | **无 GUI 入口**，模板只供测试和库夹具使用 |
| 板模式放置安装孔 | **无工具**，板模型也没有安装孔/禁布区 |
| 覆铜网络/间距编辑、覆铜顶点编辑、实例 side/rotation 编辑、板框创建、自动布线 | **未实现**（自动布线为加分项，报告里只写算法理解） |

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
- **证据**：绘制完成、属性面板（焊盘字段）、导入后库列表、重载后四张截图；`EDA-FP 1` 文件头截图。
- **关联**：`validateFootprint`、`core/footprint_io`、B 的绘图工具、C 的保存闸门。

### TC-01B DIP-8 模板往返

- **前置**：`makeDip8Footprint()` 生成 DIP-8 并写入库。**当前 GUI 没有“从模板新建”入口**。
- **步骤（自动化覆盖）**：
  1. 运行 `footprint_templates` 套件，确认 8 个焊盘、8 个引脚、丝印矩形、1 脚方形焊盘；
  2. 保存到临时库并重载；
  3. 逐项对比坐标、钻孔、阻焊、间距、丝印。
- **预期**：8 个 `PadId` 稳定；坐标与 `footprint-spec.md` 一致；重载后无差异；无校验错误。
- **证据**：套件输出；如后续增加模板入口，再补保存前/重载后两张界面截图。
- **关联**：`FootprintTemplates`、`validateFootprint`、`core/footprint_io`。

### TC-02 非法钻孔被拦截

- **前置**：示例封装已保存为 `.fp` 并导入库；记录原文件大小和修改时间。
- **步骤**：
  1. 选中 1 脚焊盘，在属性面板把钻孔改成 3 mil（低于 7.874）；
  2. 保存；
  3. 再把钻孔改成 300 mil（高于 236.220）；
  4. 保存。
- **预期**：两次都阻止落盘；提示定位到对应焊盘；磁盘上原文件不被截断或覆盖。
- **证据**：错误提示截图；文件修改时间未变。
- **关联**：`kMinDrillMil`/`kMaxDrillMil`、`validateFootprint`、保存闸门。

### TC-03 库增删查

- **前置**：库中至少两个封装（内置 `example` + 手工导入的一个）。
- **步骤**：
  1. 在库面板输入筛选词，确认列表按名称/ID 过滤；
  2. 用封装编辑器新建一个封装，保存为 `.fp`；
  3. 在库面板点“导入”，选择该 `.fp`，列表出现新条目；
  4. 删除一个封装，取消一次，再确认删除；
  5. 再次筛选已删除的条目。
- **预期**：筛选结果正确；取消删除不改变库；确认删除后列表和索引同步；再次筛选为空。
- **证据**：库面板三张截图（筛选、取消、删除后）。
- **关联**：`LocalLibraryService`、`ILibraryService`、`EDA-LIB 1`。GUI 没有“保存到库”，入库统一走“导入 `.fp`”。

### TC-04 层组与激活层

- **前置**：打开 PCB 示例；默认 3 组/7 层。**组增删改/改名/排序在 PR #14 合并后才有界面入口**；当前基线只执行第 4～7 步和只读层树检查，组编辑按 `c_layer_service` 套件验证。
- **步骤**：
  1. 改名一个层组为 `Mechanical`；
  2. 调整组间 `stackOrder`；
  3. 改组内层顺序，改一个层的颜色；
  4. 切换底层铜为激活层，画一条走线；
  5. 隐藏底层铜，再显示；
  6. 切换顶层铜为激活层，再画一条；
  7. 保存并重载。
- **预期**：层组名、组间顺序、组内顺序、颜色在重载后不变（PR #14 后）；第一条走线 `layer=1`，第二条 `layer=0`；隐藏/显示只影响显示，不改模型；面板与画布状态一致。
- **证据**：层组面板调整前后、两条走线属性、重载后层组截图。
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
- **证据**：正常导入截图 + 两种错误提示截图。
- **关联**：`loadNetlist`/`resolveNetlistPins`（A）、`MainWindow::importNetlistFile`（B）、`NetlistService` 与板级校验（C）。

### TC-06 L/Z 布线与连通

- **前置**：示例板已打开；两个实例已放置；N001 连接两个引脚。**当前基线只有 HV 布线，Z/VH 模式、过孔工具、DRC/连通面板都要等 PR #14 合并。**
- **步骤**：
  1. 用 HV L 形从一个引脚连到另一个引脚（当前基线可执行）；
  2. 撤销，再用 Z 形重连（PR #14 合并后）；
  3. 在异网走线上跨接一条 N001 走线，检查 DRC（PR #14 合并后）；
  4. 从顶层画走线 → via1 到底层 → 底层一段走线 → via2 回顶层，检查连通（PR #14 合并后）。
- **预期**：L/Z 路径严格正交；同网连通状态变“已连”；异网交叉被 DRC 标记；两个 via 分别连接 from/to 层，底层段通过两个 via 合并进 N001；单个 via 不会让网络假连通。PR #14 合并前，第 2～4 步的对应结论由 `c_orthogonal_router`、`c_connectivity`、`c_drc` 套件输出代替。
- **证据**：L 走线一张截图（当前基线）；合并后补 Z、via 链、DRC、连通状态截图。
- **关联**：`orthogonalPath`、`RouteTool`、`via`/`connectivity`、`drc`。

### TC-07 覆铜与避让

- **前置**：底层有 GND 网络；板框内有一块空白区。**GUI 的覆铜工具只传层和多边形，网络默认为空、间距默认 10 mil，没有网络/间距/优先级入口**；网络指定、间距修改和同网接入由 `CopperPourService` 与 `tst_copper_pour` 覆盖。
- **步骤**：
  1. 在底层画闭合覆铜（未分配网络、默认 10 mil）；
  2. 画一条异网走线靠近覆铜，检查 DRC（DRC 面板在 PR #14 后）；
  3. 选中覆铜，删除，再重建；
  4. 用测试夹具调用 `CopperPourService::add` 指定 GND 和 10 mil，再画同网走线进入覆铜（自动化覆盖）。
- **预期**：GUI 能创建/删除未分配网络的覆铜；异网靠近由 `c_drc` 判定；同网接入和间距保持由 `c_copper_pour` 判定；覆铜顶点编辑未实现，本用例不覆盖。
- **证据**：覆铜区、删除后重建两张截图 + 套件输出。
- **关联**：`PourTool`、`CopperPourService`、`drc`。

### TC-08 板文件保存与重载

- **前置**：板上至少有 2 个实例、2 条走线、1 个 via、1 块覆铜、1 个矩形板框。**GUI 没有实例 side/rotation 编辑**，`exampleBoard()` 的 U2 已经是 `side=bottom`、180°，直接用它作为底面样本；仓库也没有 L 形 `.brd` 夹具，多边形板框只能由测试内存构造。
- **步骤**：
  1. 打开 PCB 示例，确认 U2 是底面实例；
  2. 保存 `.brd`；
  3. 关闭，重新打开；
  4. 对比实例 `refdes`、位置、旋转、side；
  5. 对比走线/过孔/覆铜的 ID、层、网络、点列；
  6. 对比层组、颜色、`stackOrder`；
  7. 多边形/凹形板框由 `tst_board`、`tst_layout_service` 的内存用例覆盖，不要求界面创建。
- **预期**：全部一致；ID 不变；底面实例镜像正确；层组顺序不变；文件头为 `EDA-BRD 1`，单位 `mil`。GUI 只有矩形板框（示例板 2400×1400），不把 L 形夹具写成现有文件。
- **证据**：保存前后对比截图；底面实例；文件头。
- **关联**：`core/board_io`、`Document::save/load`、`validateOutline`。

### TC-09 多元件网格布局

- **前置**：导入 4 个 `example` 封装的实例，板框 2400×1400 mil。
- **步骤**：
  1. 执行“自动摆放”（**当前 `PlaceTool` 不按选择过滤，会重排板上全部实例**，先确认没有不想动的对象）；
  2. 检查包围盒是否重叠、是否越界；
  3. 撤销，确认恢复原位。
- **预期**：4 个实例不重叠、全部在板框内、按行优先排列；撤销恢复原坐标。
- **证据**：布局前后截图；状态栏提示。板模式属性面板只显示层/实例/走线数量摘要，不显示实例坐标。
- **关联**：`gridLayout`、`layoutInstances`、`PlaceTool`、`ReplaceBoardCommand`。

### TC-10 安装孔与禁布区

- **前置**：封装模式可放置安装孔；板框由示例板提供（2400×1400 mil）。
- **步骤（封装模式 + 自动化）**：
  1. 在封装模式放置安装孔，钻孔 125 mil，金属化关闭，禁布区 50 mil；
  2. 保存封装并重载，确认字段不变；
  3. 安装孔的越界和间距规则由 `footprint_validation`/`c_pad_geometry` 覆盖。
- **预期**：安装孔完整落在封装包围盒内；重载后钻孔、金属化、禁布区不变。**板模型没有安装孔和禁布区，`board_validation`/`drc` 也没有 keepout 规则**，因此本用例不声称板级禁布区已实现。
- **证据**：封装模式安装孔属性截图 + 套件输出。
- **关联**：`MountingHole`、`validateFootprint`、`instanceBounds`。

---

## 6. 失败路径与边界

| 场景 | 预期 | 验证层 |
|---|---|---|
| 板框内放不下网格 | 返回失败，实例保持原位，不产生半成品布局 | `c_grid_layout`/`c_layout_service` |
| 走线起点或终点在板框外 | 拒绝落点或 DRC 提示 | GUI/`c_drc` |
| via 的 from/to 相同或非铜层 | 拒绝创建 | `c_board`/`c_board_validation`（GUI 无过孔工具） |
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

1. `ctest 18/18` 套件通过，0 失败；当前基线 265 个测试入口（264 业务 + 1 初始化）；B 的 PR #14 合并后按 272 个业务函数重跑。
2. 手工用例中，TC-01A、TC-02、TC-03、TC-05、TC-08、TC-09 至少各有一张截图；TC-04、TC-06、TC-07 在 PR #14 合并后补组编辑/Z/via/DRC/覆铜网络证据，合并前用 `c_layer_service`、`c_connectivity`、`c_drc`、`c_copper_pour` 输出代替；TC-01B、TC-10 用套件输出，并写明 GUI 缺口。
3. Release 构建一次，无新增警告；Debug 可选。
4. 保存/载入 round-trip 无字段丢失。
5. 两份报告各有至少 2 张本人模块截图；B 的 7 张工作流截图（PR #14 合并后位于 `docs/images/b-workflow/`）可复用于实验二。
6. 已知缺陷清单里没有“阻断/严重”未修复项。

时间不足时的保底顺序：TC-01A → TC-02 → TC-03 → TC-08 → TC-06 → TC-05 → TC-04 → TC-09 → TC-07 → TC-10。TC-07 和 TC-10 可以降级为“一张截图 + 套件输出 + 说明”，但不能完全无证据。

---

## 9. 需求追溯

| PPT 要求 | 用例 | 证据 |
|---|---|---|
| 实验一 UI、按钮、绘图区 | TC-01A | 主窗口截图 |
| 线/弧/矩形/多边形/文本 | TC-01A | 五种图元各一张截图 |
| 复合图形构成封装、栅格对齐 | TC-01A | 组合图元 + 吸附前后 |
| 焊盘/引脚：形状、钻孔、阻焊、间距 | TC-01A、TC-02 | 属性面板 + 拦截提示 |
| 引脚/过孔工具 | TC-01A、TC-06 | 引脚放置截图；via 链截图在 PR #14 合并后补，当前用 `c_board`/`c_connectivity` 输出 |
| 安装孔 | TC-10 | 封装模式截图 + 套件输出（板级禁布区未实现） |
| 丝印线宽 | TC-01A | 创建时分别用 10/15 mil 绘制两张图；打开后可读不可改，往返保持由 `tst_core` 覆盖 |
| 封装保存/载入、库管理 | TC-01A、TC-03 | 重载对比、库面板 |
| 工业标准封装 | 规格表 | `footprint-spec.md` |
| 层组管理 | TC-04 | 层组调整前后（PR #14 后）；当前用 `c_layer_service` 输出 |
| 板框 | TC-08、TC-09 | 矩形板框（2400×1400）；多边形/凹形板框由内存用例覆盖 |
| 组织元件、走线、过孔 | TC-06、TC-08 | 板文件对比 |
| 多元件简单布局 | TC-09 | 布局前后 |
| 引脚电气连接 | TC-05、TC-06 | 网表 + 连通状态 |
| 覆铜绘制与管理 | TC-07 | 覆铜截图 + `c_copper_pour` 输出（GUI 无网络/间距编辑） |
| 覆铜避让 | TC-07 | DRC 提示（PR #14 合并后） |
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

截图命名：B 的自动化工作流截图为 `docs/images/b-workflow/01-layer-tree.png` 到 `07-save-reload.png`（PR #14 合并后可用）；其余手工截图放 `docs/images/`，按 `tc编号-内容-a/b.png` 命名。
