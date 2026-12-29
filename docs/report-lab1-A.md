# 实验一 电路板元件封装的设计与管理——实验报告（A）

> 状态：正文成稿，截图已补（2026-12-29）
> 姓名：（A 同学）　班级：（待填）　学号：（待填）
> 本人角色：A（数据与存储）

---

## 封面

- 课程：EDA 软件设计 I
- 实验：实验一 电路板元件封装的设计与管理
- 姓名：（A 同学）
- 班级：（待填）
- 学号：（待填）
- 日期：2026 年 12 月

---

## 一、本人在本实验中的工作

本人负责实验一的**封装对象模型、文件格式、元件库存储和几何原语**，不实现 B 的界面与交互，也不实现 C 的工艺校验和标准模板。具体代码：

| 文件 | 内容 |
|---|---|
| `core/types.h`、`core/units.h`、`core/status.h` | 基础类型、单位约定（mil）、`Status`/`Result<T>` 错误返回 |
| `core/primitive.h` | 丝印线/弧/矩形/多边形/文本的多态基类与值类型 |
| `core/footprint.h/.cpp` | `Footprint`/`Pad`/`Pin`/`MountingHole` 模型、`addPad`/`removePad`、深拷贝、`exampleFootprint` |
| `core/io.h`、`core/io_internal.h` | 文件读写公共接口与内部工具 |
| `core/footprint_io.cpp` | `EDA-FP 1` 封装文件编码/解码与结构校验 |
| `core/library.h/.cpp` | `FootprintLibrary`：封装库目录、ID 校验、索引 `EDA-LIB 1`、原子存取 |
| `core/geometry.h/.cpp` | 点/线段/多边形距离、线段相交、点在多边形内、包围盒 |
| `core/api.cpp` | 公共读写/校验入口的统一异常包装（供 demo、测试和上层调用） |
| `examples/core_demo.cpp`、`examples/footprints/example.fp` | 命令行演示与封装样例 |
| `tests/tst_core.cpp`（11 个用例，含距离/底面变换/包围盒）、`tests/tst_geometry.cpp`（21 个用例，线段相交/凹多边形） | 模型、格式、库、几何的 Qt Test 用例 |
| `docs/footprint-format.md` | 封装文件格式说明 |

---

## 二、实验目的

1. 理解封装对象如何聚合焊盘、引脚、安装孔和丝印图元，以及各字段的物理含义。
2. 掌握用稳定的 `PadId` 建立 Pin 到 Pad 的引用，避免两处重复保存坐标。
3. 掌握带版本头的行式文本格式设计、严格解析、编码规范化和 round-trip 测试。
4. 掌握元件库目录组织、ID 安全校验、索引生成与原子保存。
5. 为 B 的画布/命令和 C 的校验/模板提供稳定、不依赖 GUI 的 `core` 数据层。

---

## 三、实验原理

### 3.1 封装对象模型

封装 `Footprint` 聚合四类对象：`Pad`（焊盘）、`Pin`（引脚）、`MountingHole`（安装孔）和丝印图元。焊盘保存编号、形状（圆/矩形/椭圆/长圆/圆角矩形）、中心坐标、宽高、钻孔、阻焊扩展 `maskMargin`、安全间距 `clearance`、圆角半径和所属层；引脚只保存编号、名称、电气类型和 `PadId`，不重复保存坐标；安装孔保存位置、孔径、是否金属化和禁布环宽；丝印通过 `PrimitivePtr` 多态持有线、弧、矩形、多边形和文本，统一带层、线宽和填充属性。`Footprint::addPad` 按 `nextPadId` 分配单调递增的稳定 ID，`removePad` 在仍被引脚引用时拒绝删除并保持模型不变；封装拷贝构造函数对丝印图元做深拷贝，使命令快照与编辑中的文档互不影响。

### 3.2 文件格式与解析

封装文件采用带版本头的行式文本格式 `EDA-FP 1`，不引入 JSON 依赖。行内以空白分隔 token，字符串支持引号与 `\\`、`\"`、`\n`、`\r` 转义。解析器按严格语法检查：头必须是 `EDA-FP 1`，必要时记录 `units`、`id`、`name`，数字格式用正则约束（整数不能有前导零或多余符号、ID 必须为正整数且不等于无效 ID），引脚引用的焊盘必须存在且引脚编号唯一（未被引脚引用的焊盘由 C 的制造校验给出警告，不阻止编码/解码），未知记录、缺 `end` 或文件截断都返回带行号的中文错误。编码时对字符串统一加引号并转义，保证同一模型编码结果稳定，round-trip 可通过比较编码文本判定一致。

### 3.3 元件库与持久化

元件库 `FootprintLibrary` 以根目录下的 `footprints/` 存放 `<id>.fp`，根目录 `index.idx` 保存 `EDA-LIB 1` 索引快照。库 ID 限制为 1～64 位小写字母、数字、下划线和短横线且首位为字母或数字，并拒绝 Windows 保留文件名（`con`、`nul`、`com1` 等），从根本上防止路径穿越和跨平台大小写冲突。保存先用 `QSaveFile` 写入临时文件再原子提交，写入中断或校验失败不会覆盖旧文件；`list()` 以扫描 `footprints/` 为实时索引，`rebuildIndex()` 重建索引文件，二者在测试中互相验证。

### 3.4 几何原语

`core/geometry` 提供点/线段/多边形距离、线段相交、包围盒预筛与点在多边形内判断。距离计算统一使用 mil 和 `double`，所有比较带回差 `kEpsilonMil`；凹多边形不能用圆心或四角近似，因此以边与多边形逐一求交并配合点在多边形内判断，为 C 的焊盘/板框/DRC 规则提供可复用的基础函数。

---

## 四、实验内容

1. 定义 `Footprint`、`Pad`、`Pin`、`MountingHole` 和各丝印图元的 C++ 值类型与拷贝语义。
2. 实现 `EDA-FP 1` 编码/解码、严格数字与引用校验、错误信息带行号。
3. 实现 `FootprintLibrary` 的保存、加载、列表、删除、导入、索引重建和 ID 安全校验。
4. 实现几何距离、线段相交和点在多边形内等基础算法。
5. 编写 `core_demo` 演示程序：生成样例封装、写库、重建索引、重载并比较编码；准备 `example.fp` 样例。
6. 编写 `tst_core` 单元测试，覆盖稳定 ID、深拷贝、损坏数据、错误版本、截断文件、保存失败不覆盖、库重建和路径穿越拒绝等场景。
7. 维护 `docs/footprint-format.md`，供 B/C 对接。

---

## 五、实验步骤

### 5.1 需求分析

- 从 PPT 与初版计划提取：焊盘/引脚/安装孔/丝印的对象字段、文件格式带版本头且不引入 JSON、元件库可增删查、保存不能损坏旧数据。
- 从分工方案确认：A 提供 `core/*.h` 和可编译实现，B 负责 UI/画布/命令，C 负责校验/模板/算法。
- 明确约束：坐标统一 mil、模型 Y 向上、ID 稳定、文件失败不覆写、`core` 不依赖任何 GUI 类型。

### 5.2 详细设计

- 引用用 `PadId` 而非数组下标，删除、撤销、回读都只认稳定 ID。
- 错误统一用 `Status`/`Result<T>`，解析错误尽量带行号与字段名；失败时模型与原文件保持不变。
- 用 `QSaveFile` 做到原子提交；库 ID 正则白名单 + 保留名校验防路径穿越。
- 丝印图元用 `PrimitivePtr` 多态存储，拷贝构造逐项 `clone()`，移动语义默认即可。
- 枚举所有格式字段与记录，写成 `footprint-format.md`，保证编码/解码对称。

### 5.3 代码实现

| 步骤 | 文件 |
|---|---|
| 基础类型、单位、状态 | `core/types.h`、`core/units.h`、`core/status.h` |
| 图元与封装模型 | `core/primitive.h`、`core/footprint.h/.cpp` |
| 封装文件格式 | `core/footprint_io.cpp`、`core/io_internal.h` |
| 元件库与索引 | `core/library.h/.cpp` |
| 几何原语 | `core/geometry.h/.cpp` |
| 演示与样例 | `examples/core_demo.cpp`、`examples/footprints/example.fp` |
| 测试 | `tests/tst_core.cpp` |

### 5.4 测试用例

| 编号 | 场景 | 预期 |
|---|---|---|
| UT-CORE-01 | 稳定 PadId 分配与删除被引用焊盘 | ID 单调递增；有 Pin 引用时删除失败且模型不变 |
| UT-CORE-02 | 深拷贝封装 | 改副本不影响原对象，丝印图元各自独立 |
| UT-CORE-03 | 编码/解码 round-trip | 重载后字段与编码一致 |
| UT-CORE-04 | 损坏/错误版本/截断文件 | 返回中文错误，不产生半成品模型 |
| UT-CORE-05 | 非法数字、前导零、无效 ID | 解析拒绝并给出行号 |
| UT-CORE-06 | 保存失败不覆盖旧文件 | 原文件字节不变 |
| UT-CORE-07 | 库 ID 路径穿越 / 保留名 | 拒绝保存 |
| UT-CORE-08 | 库索引重建、列表、删除 | 索引与目录一致，删除后列表同步 |
| UT-CORE-09 | 带引号、反斜杠、换行、中文的字符串 | 编码解码一致 |
| UT-CORE-10 | 距离、包围盒、底面变换（`tst_core`）；线段相交、凹多边形 `containsPoint` 在 `c_geometry` 21 个用例 | 与解析值/回差一致 |
| UT-CORE-11 | 超过 2^53 的 ID | 按字符串解析不丢精度 |

实际测试命令：

```text
ctest --test-dir build --output-on-failure
```

结果：`core`、`c_geometry`、`c_board` 等 18 个套件全部通过，其中 `core` 11 个用例通过。

---

## 六、实验结果

| 编号 | 内容 | 截图 |
|---|---|---|
| 图 1 | `eda_core_demo` 运行结果（实际输出渲染图）：保存封装、重建索引、重载并比较 `EDA-FP` 编码通过（4 焊盘、4 引脚、5 类丝印图元） | ![图 1 core_demo 输出](images/a-lab1/01-core-demo.png) |
| 图 2 | `examples/footprints/example.fp` 内容（样例文件渲染图）：`EDA-FP 1` 文件头、pad/pin/silk 记录 | ![图 2 EDA-FP 1 文件记录](images/a-lab1/02-fp-format.png) |
| 图 3 | GUI 元件库面板读取 `EDA-LIB 1` 索引（界面截图）：显示 `example` 与导入的 `TC-03 库演示` | ![图 3 元件库面板](images/c-cases/tc-03-library-import.png) |

图 1、图 2 由 `eda_core_demo` 的实际 stdout 与 `example.fp` 原文渲染为图片（非终端窗口截图），可用 `python scripts/render_report_images.py` 重新生成；图 3 为 GUI 实际运行截图。

数据结果：

- 演示程序输出 `PASS: saved, indexed, reloaded; 4 pads, 4 pins, 5 primitives`，库目录生成 `footprints/example.fp` 与 `index.idx`。
- 编码/解码 round-trip 后，`Pad` 的 id/number/shape/pos/size/drill/mask/clearance/cornerRadius/layer、`Pin` 的 number/name/type/padId、丝印 kind/layer/width/filled 全部一致。
- 失败路径：非法 ID、路径穿越、保留名、错误版本、截断文件、保存失败均返回错误，且原文件字节不变。

---

## 七、心得体会

文件读写里最容易忽略的是“失败之后的状态”。最初保存直接写目标文件，一旦校验在写入中途失败就会留下半截文件；改用 `QSaveFile` 先写临时文件再提交，并专门写了“保存失败不覆盖旧文件”的测试，才把这类问题钉死。解析端也一样：版本不对、缺 `end`、数字带多余符号都返回错误，而不是“尽量读出一点”。

第二个坑是 ID。需求里 ID 可能很大，用 `double` 或宽松的整数转换会在超过 2^53 后丢精度；最后统一按字符串正则校验再转换，错误信息带行号，排查时能直接定位到具体记录。同理，封装拷贝时丝印是 `unique_ptr`，默认浅拷贝会双重释放，只能在拷贝构造里逐个 `clone()`。

第三个坑是库路径安全。最初只用“ID 不能含 `/`、`\`”防穿越，后来补成白名单正则，并拒绝 Windows 保留文件名（`con`、`nul`、`com1` 等），否则在 Windows 上会出现“保存成功但文件打不开”或大小写冲突。

几何函数看起来简单，实际最花时间的是凹多边形和回差：只查四角或只比中心线都会漏，最后用线段相交 + 点在多边形内判断，并统一 `kEpsilonMil`，后面 C 的 DRC 可以直接复用这些原语。

---

## 八、AI 使用记录

| 日期 | 工具 | 提示词摘要 | 生成/修改内容 | 自己改了什么 | 如何验证 |
|---|---|---|---|---|---|
| 2026-11-02 | Codex | 按三人分工完成实验一 A 部分（模型、格式、库、测试、演示） | `core` 模型、行式文件读写、目录库、Qt Test、CMake、`core_demo`、使用文档 | 统一 Status/Result 错误约定、Silk 命名、EDA-FP 头、独立 units.h | MSVC/MinGW 构建与 Qt Test，详见 `verification.md` |
| 2026-11-09 | Codex | 完成实验二 A 部分（独立网表、引脚映射、几何、样例） | `netlist_io`、`resolveNetlistPins`、几何距离原语、`board-demo` 样例与回归用例 | 修正底面转换顺序、ID/坐标解析与回差 | MSVC v143 构建、CTest、样例演示通过 |
| 2026-11-16 | Codex | 核对整合分支、恢复文档、更新根工程构建说明和 A 组报告 | `verification.md`、`board-format.md`、`core-port-review.md`、A 报告正文 | 比较 B 的四处 core 修复，核对无回退 | `ctest` 18/18 |
| 2026-12-29 | Claude Code | 补全 A 报告正文与截图 | 重写 `report-lab1-A.md`，由 `eda_core_demo` 实际输出与 `example.fp` 生成 2 张证据图 | 核对截图内容、测试数字与链接 | 运行 `eda_core_demo`，`ctest 18/18` |

> 详细记录见仓库 `docs/ai-log.md` 与 `docs/verification.md`。

---

## 九、附录

- `core/types.h`、`core/units.h`、`core/status.h`、`core/primitive.h`
- `core/footprint.h/.cpp`、`core/io.h`、`core/io_internal.h`、`core/footprint_io.cpp`
- `core/library.h/.cpp`、`core/geometry.h/.cpp`、`core/api.cpp`
- `examples/core_demo.cpp`、`examples/footprints/example.fp`
- `tests/tst_core.cpp`
- `docs/footprint-format.md`、`docs/verification.md`
