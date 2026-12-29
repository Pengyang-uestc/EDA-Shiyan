# 接口变更记录

2026-11-02：新增实验一 A 模块首版（待团队评审，未宣称已冻结）。

- 按仓库 CONVENTIONS v1.1 / DECISIONS v1.1 采用 Status/Result、Silk 前缀、FootprintLibrary、EDA-FP 1 / EDA-LIB 1。
- Pin 使用 PadId，不采用 PDF 早期页的数组下标说法。
- `nextPadId` 由模型维护；按 D6，文件载入后设置为现存最大 PadId + 1。文档打开期间 ID 递增且不复用。
- Footprint 显式深拷贝，支持 B 的命令快照；所有运行时指针均为短期借用。
- 安装孔字段严格按 D4 定稿。
- 库 list 以扫描 footprints/ 为实时索引；rebuildIndex 写出 EDA-LIB 1 到 index.idx。
- io、library 是低层结构/存储接口，C 的工艺校验必须先于保存调用。

2026-11-02：新增实验二 A 板级核心（待 B/C review，接口仍未冻结）。

- 新增 `Board`/层组/板层/实例/走线/过孔/覆铜/网络模型、稳定 ID 分配和几何 helper。
- 新增 `EDA-BRD 1` 编码、解析、引用校验、原子保存；网络清单按板文件 `net` 记录解析。
- `FootprintResolver` 以同步 `Result<Footprint>` 值回传库封装，避免跨层借用生命周期。
- 未新增独立网表格式、DRC、制造规则、GUI 或 `app/services.h`；C 的 `validation.h` 提案待 A/C 单独确认。

2026-11-09：补全实验二 A 接口。

- 新增 `decodeNetlist/loadNetlist` 和 `resolveNetlistPins`，按 COMP/NET 导入独立网表并解析到稳定焊盘 ID。
- 新增线段间、点到多边形、线段到多边形距离及包围盒预筛。板文件的 D4.3 字段保持兼容。
- 新增 `eda_board_demo` 和配套样例，供 B/C 用相同板数据联调。

2026-11-16：C 的规则/算法接入 B 的应用接口（PR #12，已并入 `integration/eda`）。

- `core/validation.h`：`Issue` / `IssueSeverity` / `issue_code::*` 作为封装、板级、层、覆铜共享的结果类型；`core/manufacturing_rules.*` 提供钻孔、环宽、阻焊、间距、丝印、线宽和板边阈值。
- `app/manufacturing_services.*` 的 `ManufacturingValidationService` 实现 `IValidationService`：构造注入 `eda::FootprintResolver`；`validateFootprint` 调 `eda::validateFootprint`，`validateBoard` 调 `eda::validateBoardManufacturing` 并把 `eda::validateFootprint` 作为封装规则回调；`eda::Issue` 映射为 `ValidationIssue`，错误码以 `[CODE] message` 前缀写入消息，`padId` 保留；未注入 resolver 时返回失败而不是崩溃。
- `app/manufacturing_services.*` 的 `LayerModelService` 实现 `ILayerService`：`model()` 仍返回扁平模型，供当时的层面板使用；另提供 `treeModel()` 两级树给 B-3；`ServiceRoles` 此时只有 `IdRole/NameRole/LayerIdRole/LayerColorRole/LayerTypeRole`。
- `feat_pcb/drc_report.h`：`collectDrcIssues(const DrcResult&)` 和 `collectDrcIssues(const Board&, const FootprintResolver&, const DrcRules&)` 把 `violations`/`errors` 映射为 `DrcIssue`；`DrcIssueKind::Clearance` 对应间距违规，`Resolution` 对应封装/焊盘解析失败且 code 固定为 `DRC_RESOLVE_ERROR`，每条带 `refdes/padId/trackId/viaId/pourId` 以便定位。

2026-11-16：B 的集成任务把适配器并入 `app/c_services.*`（PR #14，2026-12-27 已并入 `integration/eda@7b63f2c`）。

- 删除 `app/manufacturing_services.*`，保留一份 `app/c_services.*`，避免同名类重复定义；校验适配保留注入 resolver、`[CODE] message` 前缀和空 resolver 兜底。
- `LayerModelService::model()` 改为返回“组 → 层”两级树；`ServiceRoles` 增加 `IsGroupRole/GroupIdRole/StackOrderRole`，层行使用 `LayerIdRole/LayerColorRole/LayerTypeRole/StackOrderRole`；没有 Board 时退回 6 个标准层平铺。
- `tests/tst_c_services.cpp` 改为包含 `app/c_services.h`，层断言从扁平列表改成两级树。

2026-12-27：PR #14 合并后新增命令行入口与截图约定（`integration/eda@7b63f2c`）。

- `eda_gui --screenshot-dir <目录>`：一次生成 7 张实验二工作流截图（加载示例板 → 导入网表 → 连通检查 → 自动摆放 → Z_V 预览 → 真实跨层布线 → 覆铜 → 真实 DRC → 保存重载），需 Windows 原生平台。
- `eda_gui --screenshot-lab1 <目录>`：一次生成 4 张实验一截图（DIP-8 模板、焊盘属性、非法钻孔拦截、保存重载）。
- `RouteTool`/`ViaTool` 生成的走线和过孔当前不写 net 标签，DRC 按未分配网络比较；`LayerService::renameGroup` 与层组 ID 1..3 保留为接口增量。

2026-12-29：新增 `eda_gui --screenshot-cases <目录>`，生成 TC-01A/03/09/10 的 16 张用例截图；`LibraryPanel` 的筛选框增加对象名 `librarySearchEdit`（只影响自动化定位，不改变筛选逻辑）。

2026-12-29：完善界面与交互缺口（`fix/final-gaps-2`）。

- `eda::InstanceLayoutOptions` 新增 `QVector<int> instanceIndices`：为空时 `layoutInstances` 保持原行为重排全部实例；非空时只重排这些下标的实例，结果 `positions` 仍与 `board.instances` 等长，未选中的实例保持原坐标；非法或重复下标返回失败。
- `RouteTool` 构造签名改为 `RouteTool(OrthoMode mode = HV, FootprintResolver resolver = {})`，`ViaTool` 新增 `ViaTool(FootprintResolver resolver = {})`；`render/board_tools.cpp` 的 `netAtPoint` 优先由起点焊盘（引脚→网络表）确定网络，其次取起点处已有过孔、走线的网络；生成的走线/过孔写入该 net，起点不在带网络对象上时仍为空。新增 `b_gui` 用例 `routeToolAssignsPadNet`、`viaToolAssignsPadNet`。
- `MainWindow` 文件菜单新增模板新建动作：`templateDip8Action`、`templateDip16Action`、`templateRadAction`、`templateAxialAction`，分别调用 `makeDip8/16Footprint`、`makeRad01Footprint`、`makeAxial04Footprint`。
- `LibraryPanel` 的 `QSortFilterProxyModel` 改为子类筛选，同时匹配显示名称、ID 与名称字段；`librarySearchEdit` 对象名保持不变。
- `PropertyPanel` 新增信号 `instanceEditRequested(refdes, rotationDeg, side)` 与 `pourEditRequested(id, net, clearance, priority)`，并在板模式选中单个实例/覆铜时显示“实例属性”“覆铜属性”组；`MainWindow::applyInstanceEdit`/`applyPourEdit` 通过 `ReplaceBoardCommand` 提交，覆铜字段经 `CopperPourService::setNet/setClearance/setPriority` 校验。新增 `b_gui` 用例 `propertyPanelEditsInstanceAndPour`。
- `--screenshot-dir` 的 DRC 演示冲突走线改为未分配网络（`net` 为空），使图 6 只保留 1 条人为 `TRACK_TRACK_CLEARANCE`；走线/过孔因继承焊盘 `N001` 不再产生 PAD_TRACK/VIA_TRACK 误报。
