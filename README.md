# EDA-Shiyan

电子科技大学《EDA 软件设计 I》课程实验仓库。

实验一“电路板元件封装的设计与管理”与实验二“印制电路板的绘制与电气连接”合并为一个简易 PCB 设计工具，分两轮迭代交付：

- 迭代 1：封装编辑器 + 元件库
- 迭代 2：PCB 编辑器（层组、放置布局、布线、覆铜）

技术栈：C++17 · Qt 6.11.1 Widgets · QPainter · CMake。

## 分工

| 成员 | 角色 | 主要负责 |
|---|---|---|
| A | 数据与存储 | 模型、几何、文件格式、网表、构建 |
| B | 图形与交互 | 画布、绘制、主窗口、命令框架、面板控件 |
| C | 业务规则与算法 | 封装校验与模板、库业务、层组、布局、布线、覆铜、DRC、测试 |

## 节奏

第 9 周冻结接口，第 10 周实验一闭环，第 11 周实验二前半（层组、放置、布局），第 12 周布线、覆铜、DRC、验收。每周一次 4 学时实验课，主体代码课外完成。

## 文档

- [团队统一约定 v1.1](docs/CONVENTIONS.md)
- [定稿接口与文件格式](docs/DECISIONS.md)：单位、坐标、命名、所有权、错误处理、撤销边界、接口冻结与 Git 规范。
- [测试计划 v2.3](docs/test-plan.md)：18 个 Qt Test 套件（279 个业务测试函数）与手工用例。
- 实验报告：[实验一 A](docs/report-lab1-A.md) · [实验一 B](docs/report-lab1-B.md) · [实验一 C](docs/report-lab1-C.md) · [实验二 A](docs/report-lab2-A.md) · [实验二 B](docs/report-lab2-B.md) · [实验二 C](docs/report-lab2-C.md)
- 模块说明：[A 使用与对接](docs/A-使用与对接.md) · [B 实现与验收](docs/B-实现与验收.md) · [C 模块与接口](docs/C-模块与接口.md)

## 项目目录

```text
core/      模型、几何、单位、文件、网表
render/    画布、绘制、拾取、ITool 接口
app/       主窗口、菜单、撤销栈、DocumentContext
feat_fp/   实验一：封装编辑、库管理、校验
feat_pcb/  实验二：层组、布局、布线、覆铜、DRC
tests/     Qt Test 单元/界面测试
examples/  封装、板文件、网表和命令行演示
scripts/   Windows 构建脚本与报告证据图渲染脚本
docs/      方案、约定、接口记录、测试计划、AI 记录
```

## 构建与运行

安装 Qt 6.11.1 的 MSVC 2022 x64 套件和 Ninja。在 Visual Studio 的 x64 Developer PowerShell 中打开仓库根目录，把 Qt 路径替换为本机路径。

```powershell
$qt = 'D:/Qt/6.11.1/msvc2022_64'
$env:Path = "$qt/bin;$env:Path"
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=cl "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

构建完成后，在同一终端执行 `./build/eda_gui.exe`。如 Qt 工具无法处理源码路径，可让 `scripts/build.ps1 -QtRoot $qt -Toolchain MSVC` 复制源码到新的纯 ASCII 路径并完成全量构建与测试。

在 Windows 原生桌面会话中可重新生成报告截图（`offscreen` 下中文字体显示为方框）：

```powershell
.\build\eda_gui.exe --screenshot-dir docs\images\b-workflow
.\build\eda_gui.exe --screenshot-lab1 docs\images\c-lab1
.\build\eda_gui.exe --screenshot-cases docs\images\c-cases
```

## 数据层与对接

- [本机运行与 B/C 接入](docs/A-使用与对接.md)
- [封装文件格式](docs/footprint-format.md)
- [板文件格式](docs/board-format.md)
- [接口变更记录](docs/interface-changelog.md)
- [验证记录](docs/verification.md)
- [封装规格提取表](docs/footprint-spec.md)
- [AI 使用记录](docs/ai-log.md)

入口是 `CMakeLists.txt`；核心库目标 `eda_core`，命令行演示 `eda_core_demo`，Qt Test 目标 `test_core`。
