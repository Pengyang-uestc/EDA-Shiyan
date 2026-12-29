# 实验二 印制电路板的绘制与电气连接——实验报告（A）

> 状态：正文成稿，截图已补（2026-12-29）
> 姓名：（A 同学）　班级：（待填）　学号：（待填）
> 本人角色：A（数据与存储）

---

## 封面

- 课程：EDA 软件设计 I
- 实验：实验二 印制电路板的绘制与电气连接
- 姓名：（A 同学）
- 班级：（待填）
- 学号：（待填）
- 日期：2026 年 12 月

---

## 一、本人在本实验中的工作

本人负责实验二的**板级数据模型、.brd 持久化、独立网表解析、几何距离原语和板级结构校验**，不实现 B 的画布/面板/交互，也不实现 C 的布局、布线、覆铜、连通、DRC 与制造规则。具体代码：

| 文件 | 内容 |
|---|---|
| `core/board.h/.cpp` | `Board`/`LayerGroup`/`BoardLayer`/`Instance`/`Track`/`Via`/`CopperPour`/`Net` 模型、稳定 ID 分配、结构校验 |
| `core/board_io.cpp` | `EDA-BRD 1` 板文件编码/解码、引用解析、原子保存 |
| `core/netlist_io.cpp` | 独立网表 `COMP/NET` 解析与 `resolveNetlistPins` 引脚→焊盘映射 |
| `core/geometry.h/.cpp` | 线段/多边形距离、线段相交、点在多边形内、包围盒 |
| `core/io.h`、`core/api.cpp` | 公共读写接口与 demo 包装 |
| `examples/board_demo.cpp`、`examples/board-demo.brd`、`examples/board-demo.net` | 命令行演示与板/网表样例 |
| `tests/tst_core.cpp`、`tests/tst_board.cpp`、`tests/tst_geometry.cpp` | 板模型、板文件、几何的 Qt Test 用例 |
| `docs/board-format.md` | 板文件格式、字段、版本与坐标取整说明 |

---

## 二、实验目的

1. 理解 PCB 的板级对象：板框、层组与板层、元件实例、走线、过孔、覆铜和网络。
2. 掌握“网表只描述逻辑连接，板文件保存实际布局”这一分层，以及二者如何通过 `refdes.pin → Pin → PadId` 对齐。
3. 掌握 `EDA-BRD 1` 带版本头的行式文本格式、严格解析、引用校验和原子保存。
4. 掌握底面封装的坐标变换（局部镜像 → 旋转 → 平移）和板框逆时针规范化。
5. 为 C 的 DRC、连通和覆铜提供可靠的几何距离原语与板结构。

---

## 三、实验原理

### 3.1 板模型

`Board` 统一保存板框 `outline`、层组 `groups`、板层 `layers`、实例 `instances`、走线 `tracks`、过孔 `vias`、覆铜 `pours` 和网络 `nets`。层组与板层按 `stackOrder` 排序，标准层 ID 固定为顶层/底层铜、顶层/底层丝印、顶层/底层阻焊和板框，自定义层从 100 起分配；实例只保存位号、封装 ID、原点坐标、旋转角和板面，完整封装通过注入的 `FootprintResolver` 从元件库解析。走线、过孔、覆铜各自有稳定的 `TrackId`/`ViaId`/`PourId`，由 `Board::allocate*Id` 单调分配，`insert*`/`remove*` 检查重复与无效 ID；实体结构校验 `validateBoardStructure` 检查板框为面积非零的逆时针简单多边形、层/组 ID 与顺序、实例与网络引用、走线点列和覆铜多边形等，所有失败都返回中文 `Status` 且不修改原对象。

### 3.2 网表与引脚映射

独立网表使用 `COMP <refdes> <footprintId>` 与 `NET <netName> <refdes>.<pin> ...` 两种记录。解析器 `loadNetlist` 逐个读取并记录行号，拒绝重复位号、未声明的元件引用、引脚重复分配等语法/语义错误；`resolveNetlistPins` 再通过 `FootprintResolver` 加载封装，把 `refdes.pinNumber` 沿封装的 `Pin.padId` 映射到焊盘 ID，失败时返回明确错误。网表只产“元件清单 + 网络到引脚的映射”，实际放置由 B/C 的网表服务写入 `Board::instances` 与 `Board::nets`，两者共享同一套 `refdes.pin → PadId` 标识，避免 GUI 与规则层各自维护一份引脚表。

### 3.3 板文件持久化

板文件采用 `EDA-BRD 1` 行式文本格式，记录板框顶点、层组、板层、实例、走线、过孔、覆铜、网络和对象 ID。加载时严格检查版本头、记录字段、数值格式与引用完整性（实例引用的封装能够解析、网络引用的 `refdes.pin` 存在、覆铜网络已定义、走线/过孔层为有效层等），并把板框规范为逆时针；保存前先做结构校验与坐标取整，再用 `QSaveFile` 原子提交，失败不会覆盖旧文件。样例 `examples/board-demo.brd` 与 `board-demo.net` 覆盖“2 个元件、1 个网络、7 个板层、2 条走线、1 个过孔、1 个覆铜区”的完整往返。

### 3.4 坐标变换与几何

所有坐标统一为 mil，模型 Y 向上。实例变换 `footprintToBoard` 按“底面时先沿局部 Y 轴镜像、再旋转、最后平移到实例位置”的顺序计算，顺序错会导致底面焊盘与包围盒偏移；`Instance.pos` 是封装原点而不是包围盒中心。几何模块提供点/线段到线段、多边形距离、线段相交、点在多边形内和包围盒预筛，距离比较统一带 `kEpsilonMil` 回差，凹多边形用边与多边形求交配合点包含判断，C 的焊盘几何、连通与 DRC 直接复用这些函数，不重复造距离实现。

---

## 四、实验内容

1. 定义 `Board` 及层组、板层、实例、走线、过孔、覆铜、网络结构体和 ID 分配/插入/删除接口。
2. 实现 `validateBoardStructure`：板框方向与简单性、层组/层 ID 与顺序、对象引用与数值合法性。
3. 实现 `EDA-BRD 1` 编码/解码、封装引用解析、网表引用校验和原子保存。
4. 实现独立网表解析 `loadNetlist` 与引脚映射 `resolveNetlistPins`，错误带行号。
5. 实现几何原语：线段/多边形距离、线段相交、点在多边形内、包围盒预筛和底面坐标变换。
6. 编写 `eda_board_demo`：读取 `board-demo.net` 与 `board-demo.brd`，打印网表映射与板对象数量。
7. 编写 `tst_core`、`tst_board`、`tst_geometry` 回归用例，覆盖结构、读写、几何和异常路径。
8. 编写 `docs/board-format.md`，说明字段、版本规则和坐标取整，供 B/C 对接。

---

## 五、实验步骤

### 5.1 需求分析

- 从 PPT 与初版计划提取：需要保存板框、层组、实例、走线、过孔、覆铜和网络，且保存/重载不能丢字段；网表要能解析 `COMP`/`NET` 并映射到焊盘。
- 从分工方案确认：A 负责 Board/文件/网表/几何，B 负责画布/面板/工具，C 负责层服务、布局、布线、覆铜、连通和 DRC。
- 明确接口冻结项：坐标 mil、Y 向上、稳定 ID、`EDA-BRD 1`/`EDA-NET` 行式文本、失败不改模型、底面转换顺序。

### 5.2 详细设计

- 板文件与网表分别建模：网表只描述逻辑连接，板文件保存实际布局；两者的桥梁是 `refdes.pin → Pin.padId → Pad`。
- 板模型校验分结构层（A）与制造/规则层（C），A 的 `validateBoardStructure` 只保证 ID、引用、枚举、数值与板框几何合法。
- 读入时逐行报错并带行号；写文件统一规范化（板框逆时针、坐标整数化）后 `QSaveFile` 原子提交。
- 几何模块不依赖 GUI，包围盒预筛后精确计算；凹多边形按边求交与点包含判断，避免四角近似。
- 通过 `FootprintResolver` 注入库访问，`core` 不依赖 `app`，方便 B/C 在测试中替换封装来源。

### 5.3 代码实现

| 步骤 | 文件 |
|---|---|
| 板模型与 ID 分配 | `core/board.h/.cpp` |
| 板文件格式 | `core/board_io.cpp`、`core/io_internal.h` |
| 网表解析与引脚映射 | `core/netlist_io.cpp` |
| 几何原语 | `core/geometry.h/.cpp` |
| 演示与样例 | `examples/board_demo.cpp`、`examples/board-demo.brd`、`examples/board-demo.net` |
| 测试 | `tests/tst_core.cpp`、`tests/tst_board.cpp`、`tests/tst_geometry.cpp` |

### 5.4 测试用例

| 编号 | 场景 | 预期 |
|---|---|---|
| UT-BOARD-01 | 板结构、EDA-BRD 读写、底面变换、引用与几何 | `c_board` 39 个用例通过 |
| UT-BOARD-02 | 实例/走线/过孔/覆铜/网络稳定 ID | 插入删除后 ID 不复用，重复/非法 ID 被拒绝 |
| UT-BOARD-03 | 板框逆时针规范化与非法板框 | 加载规范化；自交/面积为零/顺时针非法输入被拒绝 |
| UT-BOARD-04 | 非法保存不覆盖旧文件 | 原文件字节不变，返回错误 |
| UT-NET-01 | 正常 `COMP/NET` 网表与引脚映射 | 2 元件、1 网络，`U1.1→pad 1`、`U2.2→pad 2` |
| UT-NET-02 | 未声明元件、重复位号、未知引脚、缺封装 | 解析/映射错误带行号或对象名，不产生半成品 |
| UT-GEO-01 | 线段距离、相交、点在多边形内、包围盒 | `c_geometry` 21 个用例通过 |

实际测试命令：

```text
ctest --test-dir build --output-on-failure
```

结果：18 个套件全部通过，其中 `core` 11、`c_board` 39、`c_geometry` 21 个用例通过。

---

## 六、实验结果

| 编号 | 内容 | 截图 |
|---|---|---|
| 图 1 | `eda_board_demo examples` 运行结果（实际输出渲染图）：解析网表并把 U1.1/U2.2 映射到 example 封装焊盘，加载 EDA-BRD 板文件 | ![图 1 board_demo 输出](images/a-lab2/01-board-demo.png) |
| 图 2 | `examples/board-demo.brd` 内容（样例文件渲染图）：`EDA-BRD 1` 头、层组与板层记录 | ![图 2 EDA-BRD 1 文件记录](images/a-lab2/02-brd-format.png) |
| 图 3 | GUI 中保存 `.brd` 后由 `loadBoard` 重载（界面截图）：2 个实例、2 条走线、1 个过孔、1 个覆铜保持一致 | ![图 3 保存并重载](images/b-workflow/07-save-reload.png) |

图 1、图 2 由 `eda_board_demo` 的实际 stdout 与 `board-demo.brd` 原文渲染为图片（非终端窗口截图），可用 `python scripts/render_report_images.py` 重新生成；图 3 为 GUI 实际运行截图。

数据结果：

- `eda_board_demo` 输出：`NETLIST: 2 components, 1 nets`；`N001: U1.1 -> example pad 1`、`N001: U2.2 -> example pad 2`；`BOARD: 7 layers, 2 instances, 2 tracks, 1 vias, 1 pours`。
- 板文件重载：实例位置/旋转/板面、走线点列与层/网络、过孔 from/to 层、覆铜多边形与网络、层组顺序全部一致。
- 网表与板文件异常路径均返回中文错误，板模型与原文件保持不变。

---

## 七、心得体会

板文件与网表承担不同阶段的数据交换，最初想把网表直接写进板文件，后来发现 GUI 需要在摆放前读取网表，而板文件要保存实际布局，两者混在一起会让“导入网表 → 自动摆放”没有中间状态。分开建模后，网表解析只输出元件和网络，放置由上层服务写入 `Board`，通过 `refdes.pin → PadId` 对齐，逻辑清楚很多。

底面封装的转换顺序是第二个坑：一开始先旋转再镜像，结果底面实例的焊盘位置和包围盒偏移。按“先沿局部 Y 轴镜像、再旋转、最后平移”统一后，A 的板文件往返、C 的布局和 B 的画布才一致。同样，`Instance.pos` 是封装原点不是包围盒中心，后面 C 的布局服务需要先算包围盒中心再换算回原点。

解析器的经验是“严格一点更省心”：坐标取整、数字格式、ID 范围、引用完整性都在加载时检查并带行号报错，避免错误数据流到 C 的 DRC 里变成莫名其妙的违规。保存端用 `QSaveFile` 原子提交，“保存失败不覆盖旧文件”的回归用例一直保留着。

几何原语看似通用，但凹多边形只检查四个角一定会漏；最终用线段与多边形边求交 + 点在多边形内判断，并保留包围盒预筛，既保证正确性也让 DRC 在板子对象多时不至于全量两两计算。`core` 不依赖 GUI，C 的算法测试可以直接调用这些函数，不需要起窗口。

---

## 八、AI 使用记录

| 日期 | 工具 | 提示词摘要 | 生成/修改内容 | 自己改了什么 | 如何验证 |
|---|---|---|---|---|---|
| 2026-11-02 | Codex | 按分工完成实验一 A 部分 | 封装模型、文件读写、库、Qt Test、`core_demo` | 统一错误约定、丝印命名、文件头 | MSVC/MinGW 构建与测试 |
| 2026-11-09 | Codex | 完成实验二 A 部分 | `Board` 模型、`EDA-BRD 1`、独立网表、`resolveNetlistPins`、几何原语、`board-demo` 与回归用例 | 修正底面转换顺序、坐标/ID 严格解析、板框逆时针规范化 | MSVC v143 + Qt 6.11.1 `ctest` 通过，样例演示输出一致 |
| 2026-11-16 | Codex | 核对整合分支、更新根工程文档与 A 报告 | `board-format.md`、`core-port-review.md`、`verification.md`、A 报告正文 | 比对 B 的四处 core 修复并复核无回退 | `ctest` 18/18 |
| 2026-12-29 | Claude Code | 补全 A 报告正文与截图 | 重写 `report-lab2-A.md`，由 `eda_board_demo` 实际输出与 `board-demo.brd` 生成 2 张证据图 | 核对输出数据、截图与文件中字段 | 运行 `eda_board_demo`，`ctest 18/18` |

> 详细记录见仓库 `docs/ai-log.md` 与 `docs/verification.md`。

---

## 九、附录

- `core/board.h/.cpp`、`core/board_io.cpp`、`core/netlist_io.cpp`
- `core/geometry.h/.cpp`、`core/io.h`、`core/io_internal.h`、`core/api.cpp`
- `examples/board_demo.cpp`、`examples/board-demo.brd`、`examples/board-demo.net`
- `tests/tst_core.cpp`、`tests/tst_board.cpp`、`tests/tst_geometry.cpp`
- `docs/board-format.md`、`docs/verification.md`
