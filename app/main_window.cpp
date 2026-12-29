#include "app/main_window.h"

#include "app/demo_documents.h"
#include "app/panels.h"
#include "app/services.h"
#include "core/geometry.h"
#include "core/io.h"
#include "core/library.h"
#include "feat_fp/basic_commands.h"
#include "feat_fp/footprint_templates.h"
#include "feat_pcb/board_commands.h"
#include "feat_pcb/connectivity.h"
#include "feat_pcb/copper_pour.h"
#include "feat_pcb/drc.h"
#include "feat_pcb/layer_service.h"
#include "render/board_tools.h"
#include "render/canvas.h"

#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QInputDialog>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace {
QDoubleSpinBox* dialogLength(QWidget* parent, double value, double minimum, double maximum) {
    auto* spin = new QDoubleSpinBox(parent);
    spin->setDecimals(3);
    spin->setRange(minimum, maximum);
    spin->setValue(value);
    spin->setSuffix(QObject::tr(" mil"));
    return spin;
}

QDoubleSpinBox* dialogAngle(QWidget* parent, double value) {
    auto* spin = new QDoubleSpinBox(parent);
    spin->setDecimals(2);
    spin->setRange(-3600.0, 3600.0);
    spin->setValue(value);
    spin->setSuffix(QObject::tr("°"));
    return spin;
}

eda::Footprint blankFootprint() {
    eda::Footprint footprint;
    footprint.id = QStringLiteral("untitled");
    footprint.name = QObject::tr("未命名封装");
    return footprint;
}

eda::PadId addCasePad(eda::Footprint& footprint, int number, const QPointF& pos, eda::PadShape shape) {
    eda::Pad pad;
    pad.number = number;
    pad.shape = shape;
    pad.pos = pos;
    pad.size = QSizeF(63, 63);
    pad.drill = 32;
    pad.maskMargin = 4;
    pad.clearance = 10;
    pad.layer = eda::kTopCopper;
    const auto added = footprint.addPad(pad);
    return added.status.ok && added.value.has_value() ? *added.value : eda::kInvalidId;
}

eda::Footprint casePrimitiveFootprint(double silkWidth, const QString& id = QStringLiteral("tc01a_demo"),
                                      const QString& name = QStringLiteral("TC-01A 五种图元")) {
    eda::Footprint footprint;
    footprint.id = id;
    footprint.name = name;
    footprint.units = QStringLiteral("mil");
    const eda::PadId p1 = addCasePad(footprint, 1, QPointF(-110, 0), eda::PadShape::Rectangle);
    const eda::PadId p2 = addCasePad(footprint, 2, QPointF(110, 0), eda::PadShape::Circle);
    if (p1 != eda::kInvalidId)
        footprint.pins.append({1, QStringLiteral("1"), eda::ElectricalType::Passive, p1});
    if (p2 != eda::kInvalidId)
        footprint.pins.append({2, QStringLiteral("2"), eda::ElectricalType::Passive, p2});
    auto line = std::make_unique<eda::SilkLine>();
    line->layer = eda::kTopSilk;
    line->width = silkWidth;
    line->a = QPointF(-190, -130);
    line->b = QPointF(190, -130);
    footprint.silk.push_back(std::move(line));
    auto arc = std::make_unique<eda::SilkArc>();
    arc->layer = eda::kTopSilk;
    arc->width = 10.0;
    arc->center = QPointF(0, 20);
    arc->radius = 50;
    arc->startAngle = 0;
    arc->spanAngle = 180;
    footprint.silk.push_back(std::move(arc));
    auto rect = std::make_unique<eda::SilkRect>();
    rect->layer = eda::kTopSilk;
    rect->width = 10.0;
    rect->rect = QRectF(-190, -90, 380, 180);
    footprint.silk.push_back(std::move(rect));
    auto polygon = std::make_unique<eda::SilkPolygon>();
    polygon->layer = eda::kTopSilk;
    polygon->width = 10.0;
    polygon->filled = true;
    polygon->points << QPointF(130, -175) << QPointF(170, -175) << QPointF(150, -140);
    footprint.silk.push_back(std::move(polygon));
    auto text = std::make_unique<eda::SilkText>();
    text->layer = eda::kTopSilk;
    text->width = 10.0;
    text->pos = QPointF(-95, 120);
    text->text = QStringLiteral("TC-01A");
    text->height = 50;
    footprint.silk.push_back(std::move(text));
    return footprint;
}

eda::Footprint silkWidthFootprint(double width) {
    eda::Footprint footprint;
    footprint.id = QStringLiteral("silk_width_demo");
    footprint.name = QStringLiteral("丝印线宽 %1 mil").arg(width, 0, 'f', 0);
    footprint.units = QStringLiteral("mil");
    const eda::PadId pad = addCasePad(footprint, 1, QPointF(0, -110), eda::PadShape::Circle);
    if (pad != eda::kInvalidId)
        footprint.pins.append({1, QStringLiteral("1"), eda::ElectricalType::Passive, pad});
    auto line = std::make_unique<eda::SilkLine>();
    line->layer = eda::kTopSilk;
    line->width = width;
    line->a = QPointF(-200, 40);
    line->b = QPointF(200, 40);
    footprint.silk.push_back(std::move(line));
    auto label = std::make_unique<eda::SilkText>();
    label->layer = eda::kTopSilk;
    label->width = 10.0;
    label->pos = QPointF(-80, 90);
    label->text = QStringLiteral("%1 mil").arg(width, 0, 'f', 0);
    label->height = 50;
    footprint.silk.push_back(std::move(label));
    return footprint;
}

bool saveTextImage(const QString& path, const QString& title, const QStringList& lines) {
    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPixelSize(14);
    QImage canvas(1300, 52 + static_cast<int>(lines.size()) * 22, QImage::Format_ARGB32);
    if (canvas.isNull())
        return false;
    canvas.fill(QColor(QStringLiteral("#1E1E1E")));
    QPainter painter(&canvas);
    painter.setFont(font);
    int y = 28;
    painter.setPen(QColor(QStringLiteral("#9CDCFE")));
    painter.drawText(18, y, title);
    y += 28;
    painter.setPen(QColor(QStringLiteral("#D4D4D4")));
    for (const QString& line : lines) {
        painter.drawText(18, y, line);
        y += 22;
    }
    painter.end();
    return canvas.save(path);
}
} // namespace

MainWindow::MainWindow(ILibraryService* libraryService, ILayerService* layerService,
                       IValidationService* validationService, QWidget* parent)
    : QMainWindow(parent), m_libraryService(libraryService), m_layerService(layerService),
      m_validationService(validationService) {
    setObjectName(QStringLiteral("mainWindow"));
    setWindowTitle(tr("EDA-Shiyan · 封装编辑器"));
    resize(1380, 860);
    setMinimumSize(1000, 640);
    setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowNestedDocks);
    applyStyle();

    m_canvas = new CanvasWidget(this);
    m_canvas->setObjectName(QStringLiteral("mainCanvas"));
    setCentralWidget(m_canvas);
    m_canvas->setDocumentContext(&m_document);
    m_canvas->setFootprintResolver([this](const QString& id) {
        if (!m_libraryService)
            return eda::Result<eda::Footprint>{eda::Status::failure(tr("未注入元件库服务")), std::nullopt};
        return m_libraryService->load(id);
    });

    createActions();
    createToolBar();
    createDockPanels();
    createStatusBar();
    createMenus();
    connectSignals();

    refreshLibrary();
    if (m_layerPanel)
        m_layerPanel->refresh();
    loadExampleFootprint();
    updateTitle();
}

MainWindow::~MainWindow() = default;

Document* MainWindow::document() {
    return &m_document;
}

CanvasWidget* MainWindow::canvas() {
    return m_canvas;
}

bool MainWindow::loadExampleFootprint() {
    m_document.installFootprint(eda::exampleFootprint());
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    m_selectModeAction->setChecked(true);
    QTimer::singleShot(0, m_canvas, [this] { m_canvas->fitToView(); });
    return true;
}

bool MainWindow::loadExampleBoard() {
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("无法打开 PCB 示例"), tr("未注入元件库服务"));
        return false;
    }
    const auto existing = m_libraryService->load(QStringLiteral("example"));
    if (!existing.status.ok) {
        const auto saved = m_libraryService->save(eda::exampleFootprint());
        if (!saved.ok) {
            QMessageBox::critical(this, tr("无法打开 PCB 示例"), saved.message);
            return false;
        }
        m_libraryService->refresh();
    }
    m_document.installBoard(exampleBoard());
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    m_selectModeAction->setChecked(true);
    QTimer::singleShot(0, m_canvas, [this] { m_canvas->fitToView(); });
    statusBar()->showMessage(tr("已打开 PCB 示例"), 3000);
    return true;
}

bool MainWindow::importNetlistFile(const QString& path) {
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("网表导入失败"), tr("未注入元件库服务"));
        return false;
    }
    const auto netlist = eda::loadNetlist(path);
    if (!netlist.status.ok || !netlist.value.has_value()) {
        QMessageBox::critical(this, tr("网表导入失败"), netlist.status.message);
        return false;
    }
    const auto resolver = [this](const QString& id) { return m_libraryService->load(id); };
    const auto resolved = eda::resolveNetlistPins(*netlist.value, resolver);
    if (!resolved.status.ok || !resolved.value.has_value()) {
        QMessageBox::critical(this, tr("网表导入失败"), resolved.status.message);
        return false;
    }

    const bool replaceCurrent = m_document.mode() != Document::Mode::Board;
    eda::Board before = replaceCurrent ? emptyBoardTemplate() : m_document.boardData();
    eda::Board after = before;
    QSet<QString> existingRefdes;
    for (const auto& instance : after.instances)
        existingRefdes.insert(instance.refdes);

    const QRectF outlineBounds = after.outline.boundingRect();
    constexpr double margin = 280.0;
    constexpr double spacing = 360.0;
    const int columns =
        qMax(1, static_cast<int>(std::floor(qMax(1.0, outlineBounds.width() - margin * 2.0) / spacing)));
    int slot = static_cast<int>(after.instances.size());
    int added = 0;
    for (const auto& component : netlist.value->components) {
        auto existing = std::find_if(after.instances.begin(), after.instances.end(),
                                     [&](const eda::Instance& item) { return item.refdes == component.refdes; });
        if (existing != after.instances.end()) {
            existing->footprintId = component.footprintId;
            continue;
        }
        const int row = slot / columns;
        const int column = slot % columns;
        eda::Instance instance;
        instance.refdes = component.refdes;
        instance.footprintId = component.footprintId;
        instance.pos =
            QPointF(outlineBounds.left() + margin + column * spacing, outlineBounds.bottom() - margin - row * spacing);
        after.instances.append(instance);
        ++slot;
        ++added;
    }

    for (const auto& sourceNet : netlist.value->nets) {
        auto target = std::find_if(after.nets.begin(), after.nets.end(),
                                   [&](const eda::Net& net) { return net.name == sourceNet.name; });
        if (target == after.nets.end()) {
            after.nets.append(sourceNet);
            continue;
        }
        for (const auto& pin : sourceNet.pins) {
            const bool exists = std::any_of(target->pins.begin(), target->pins.end(), [&](const eda::PinRef& item) {
                return item.refdes == pin.refdes && item.pinNumber == pin.pinNumber;
            });
            if (!exists)
                target->pins.append(pin);
        }
    }

    const auto validation = eda::validateBoard(after, resolver);
    if (!validation.ok) {
        QMessageBox::critical(this, tr("网表导入失败"), validation.message);
        return false;
    }

    if (replaceCurrent) {
        m_document.installBoard(after);
        setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
        m_selectModeAction->setChecked(true);
        m_canvas->fitToView();
    } else {
        const auto status = m_document.pushCommand(new ReplaceBoardCommand(&m_document, before, after, tr("导入网表")));
        if (!status.ok) {
            QMessageBox::critical(this, tr("网表导入失败"), status.message);
            return false;
        }
    }
    statusBar()->showMessage(tr("已导入 %1 个元件、%2 个网络，新建 %3 个实例")
                                 .arg(netlist.value->components.size())
                                 .arg(netlist.value->nets.size())
                                 .arg(added),
                             6000);
    return true;
}

bool MainWindow::runDrcCheck() {
    if (!m_document.board() || !m_libraryService)
        return false;
    const auto resolver = [this](const QString& id) { return m_libraryService->load(id); };
    const eda::DrcResult result = eda::runDrc(m_document.boardData(), resolver);
    m_analysisPanel->showDrc(result);
    m_analysisDock->show();
    m_analysisDock->raise();
    statusBar()->showMessage(
        result.clean() ? tr("设计规则检查通过")
                       : tr("设计规则检查完成：%1 个违规，%2 个解析错误")
                             .arg(result.violations.size())
                             .arg(result.errors.size()),
        6000);
    return result.clean();
}

bool MainWindow::runConnectivityCheck() {
    if (!m_document.board() || !m_libraryService)
        return false;
    const auto resolver = [this](const QString& id) { return m_libraryService->load(id); };
    const eda::ConnectivityResult result = eda::analyzeConnectivity(m_document.boardData(), resolver);
    m_analysisPanel->showConnectivity(m_document.boardData(), result);
    m_analysisDock->show();
    m_analysisDock->raise();
    const bool clean = result.allNetsConnected() && !result.hasShorts() && result.errors.isEmpty();
    statusBar()->showMessage(clean ? tr("连通检查通过")
                                   : tr("连通检查完成：%1 组短路，%2 个解析错误")
                                         .arg(result.shortedNets.size())
                                         .arg(result.errors.size()),
                             6000);
    return clean;
}

bool MainWindow::captureWorkflowScreenshots(const QString& directory) {
    QDir target(directory);
    if (!QDir().mkpath(directory))
        return false;
    resize(1380, 860);
    show();
    QApplication::processEvents();
    const auto save = [&](const QString& name) {
        QApplication::processEvents();
        const QImage image = grab().toImage();
        return !image.isNull() && image.save(target.filePath(name));
    };

    if (!loadExampleBoard())
        return false;
    m_layerDock->show();
    m_layerDock->raise();
    if (!save(QStringLiteral("01-layer-tree.png")))
        return false;

    QTemporaryDir temporary(QDir::tempPath() + "/eda-workflow-XXXXXX");
    if (!temporary.isValid())
        return false;
    const QString netlistPath = temporary.filePath(QStringLiteral("workflow.net"));
    QFile netlist(netlistPath);
    if (!netlist.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    netlist.write("COMP U1 example\nCOMP U2 example\nNET N001 U1.1 U2.2\n");
    netlist.close();
    m_document.installFootprint(eda::exampleFootprint());
    if (!importNetlistFile(netlistPath))
        return false;
    runConnectivityCheck();
    m_analysisDock->show();
    m_analysisDock->raise();
    if (!save(QStringLiteral("02-netlist-connectivity.png")))
        return false;

    if (auto* place = findChild<QAction*>(QStringLiteral("placeToolAction"))) {
        place->trigger();
        if (m_canvas->tool())
            m_canvas->tool()->mousePress({QPointF(260, 260), Qt::LeftButton});
    }
    if (!save(QStringLiteral("03-auto-layout.png")))
        return false;

    const auto padWorld = [this](const QString& refdes, int pinNumber) -> std::optional<QPointF> {
        if (!m_libraryService)
            return std::nullopt;
        for (const eda::Instance& instance : m_document.boardData().instances) {
            if (instance.refdes != refdes)
                continue;
            const auto loaded = m_libraryService->load(instance.footprintId);
            if (!loaded.status.ok || !loaded.value.has_value())
                return std::nullopt;
            for (const eda::Pad& pad : loaded.value->pads) {
                if (pad.number == pinNumber)
                    return eda::footprintToBoard(pad.pos, instance.pos, instance.rotationDeg, instance.side);
            }
            return std::nullopt;
        }
        return std::nullopt;
    };
    const auto routeStart = padWorld(QStringLiteral("U1"), 1);
    const auto routeEnd = padWorld(QStringLiteral("U2"), 2);
    if (!routeStart || !routeEnd)
        return false;
    // 走线上方的拐点：先向上绕开同排焊盘，再横向跨到 U2 上方，不穿过任何焊盘。
    const QPointF bend(routeEnd->x(), routeStart->y() + 160.0);

    m_routeMode = eda::OrthoMode::Z_V;
    if (auto* mode = findChild<QAction*>(QStringLiteral("routeModeZvAction")))
        mode->setChecked(true);
    if (auto* route = findChild<QAction*>(QStringLiteral("routeToolAction")))
        route->trigger();
    if (auto* tool = dynamic_cast<RouteTool*>(m_canvas->tool())) {
        tool->mousePress({*routeStart, Qt::LeftButton});
        tool->mouseMove({bend, Qt::NoButton});
    }
    if (!save(QStringLiteral("04-z-route.png")))
        return false;

    // 真正提交一次跨层布线：顶层 Z_V 到拐点 → 过孔换到底层 → 底层竖直到 U2.2，再跑连通检查。
    if (auto* tool = dynamic_cast<RouteTool*>(m_canvas->tool())) {
        tool->mousePress({bend, Qt::LeftButton});
        tool->placeVia();
        tool->mousePress({*routeEnd, Qt::LeftButton});
        tool->finishRoute();
    }
    m_canvas->clearTool();
    if (!runConnectivityCheck())
        return false;

    if (auto* pour = findChild<QAction*>(QStringLiteral("pourToolAction")))
        pour->trigger();
    if (m_canvas->tool()) {
        m_canvas->tool()->mousePress({QPointF(1500, 900), Qt::LeftButton});
        m_canvas->tool()->mousePress({QPointF(2100, 900), Qt::LeftButton});
        m_canvas->tool()->mousePress({QPointF(2100, 1250), Qt::LeftButton});
        m_canvas->tool()->mousePress({QPointF(2100, 1250), Qt::RightButton});
    }
    if (!save(QStringLiteral("05-copper-pour.png")))
        return false;

    // 在顶层水平走线上方 16.5 mil（间距 4.5 mil）加一条未分配网络的冲突走线（与 N001 异网），跑真实 DRC
    // 得到可定位的间距违规列表；截完图后撤销，恢复到布线+覆铜状态再测保存重载。
    m_canvas->clearTool();
    {
        eda::Board before = m_document.boardData();
        eda::Board after = before;
        eda::Track conflict;
        conflict.id = after.allocateTrackId();
        conflict.layerId = eda::kTopCopper;
        conflict.width = 12.0;
        conflict.net.clear();
        conflict.points = {QPointF(routeStart->x() + 40.0, routeStart->y() + 96.5),
                           QPointF(routeStart->x() + 160.0, routeStart->y() + 96.5)};
        if (!after.insertTrack(conflict))
            return false;
        auto* command = new ReplaceBoardCommand(&m_document, before, after, tr("添加间距冲突走线"));
        if (!m_document.pushCommand(command).ok)
            return false;
    }
    runDrcCheck();
    m_analysisDock->show();
    m_analysisDock->raise();
    if (!save(QStringLiteral("06-drc-results.png")))
        return false;
    m_document.undo();

    const QString savedBoard = temporary.filePath(QStringLiteral("roundtrip.brd"));
    const auto resolver = [this](const QString& id) { return m_libraryService->load(id); };
    if (!eda::saveBoard(savedBoard, m_document.boardData(), resolver).ok)
        return false;
    const auto restored = eda::loadBoard(savedBoard, resolver);
    if (!restored.status.ok || !restored.value)
        return false;
    m_document.installBoard(*restored.value, savedBoard);
    statusBar()->showMessage(tr("已重载 %1").arg(QFileInfo(savedBoard).fileName()), 4000);
    m_layerDock->raise();
    if (!save(QStringLiteral("07-save-reload.png")))
        return false;
    return true;
}

bool MainWindow::captureLab1Screenshots(const QString& directory) {
    QDir target(directory);
    if (!QDir().mkpath(directory))
        return false;
    resize(1380, 860);
    show();
    QApplication::processEvents();
    const auto save = [&](const QString& name) {
        QApplication::processEvents();
        const QImage image = grab().toImage();
        return !image.isNull() && image.save(target.filePath(name));
    };

    QTemporaryDir temporary(QDir::tempPath() + "/eda-lab1-XXXXXX");
    if (!temporary.isValid())
        return false;

    const auto dip8 = eda::makeDip8Footprint();
    if (!dip8.status.ok || !dip8.value.has_value() || dip8.value->pads.isEmpty())
        return false;
    const eda::Footprint templateFootprint = *dip8.value;
    const eda::Pad originalPad = templateFootprint.pads.first();

    m_document.installFootprint(templateFootprint);
    m_document.setFilePath(temporary.filePath(QStringLiteral("dip8_w762.fp")));
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    if (m_selectModeAction)
        m_selectModeAction->setChecked(true);
    if (m_propertyDock) {
        m_propertyDock->show();
        m_propertyDock->raise();
    }
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已载入 DIP-8 模板 %1").arg(templateFootprint.id), 4000);
    if (!save(QStringLiteral("01-dip8-template.png")))
        return false;

    // 图 2：选中 1 脚焊盘，滚动属性面板让钻孔、阻焊、间距都入镜。
    m_document.setSelection({ObjectRef{ObjectType::Pad, originalPad.id, {}, 0}});
    QApplication::processEvents();
    if (auto* scroll = findChild<QScrollArea*>(QStringLiteral("propertyScrollArea"))) {
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        QApplication::processEvents();
    }
    if (!save(QStringLiteral("02-pad-properties.png")))
        return false;

    // 图 3：把钻孔改成非法值后走真实保存路径，截取制造校验拦截对话框。
    eda::Pad invalidPad = originalPad;
    invalidPad.drill = 4.0;
    eda::Footprint invalid = templateFootprint;
    invalid.pads[0] = invalidPad;
    applyEdit(templateFootprint, invalid, tr("修改焊盘钻孔"));
    bool captured = false;
    QTimer::singleShot(0, this, [&]() {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) {
            qWarning("Lab1 screenshot: validation dialog did not appear");
            return;
        }
        QApplication::processEvents();
        captured = !box->grab().toImage().isNull() && box->grab().save(target.filePath(QStringLiteral("03-invalid-drill.png")));
        box->accept();
    });
    m_saveAction->trigger();
    if (!captured)
        return false;

    // 图 4：恢复合法焊盘，保存 .fp 后重新载入。
    applyEdit(invalid, templateFootprint, tr("恢复焊盘钻孔"));
    if (m_validationService && !m_validationService->validateFootprint(m_document.footprintData()).isEmpty())
        return false;
    m_saveAction->trigger();
    if (!m_document.isClean() || m_document.filePath().isEmpty())
        return false;
    const auto reloaded = eda::loadFootprint(m_document.filePath());
    if (!reloaded.status.ok || !reloaded.value.has_value())
        return false;
    m_document.installFootprint(*reloaded.value, m_document.filePath());
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已重载 %1").arg(QFileInfo(m_document.filePath()).fileName()), 4000);
    return save(QStringLiteral("04-save-reload.png"));
}

bool MainWindow::captureCaseScreenshots(const QString& directory) {
    QDir target(directory);
    if (!QDir().mkpath(directory))
        return false;
    resize(1380, 860);
    show();
    QApplication::processEvents();
    const auto save = [&](const QString& name) {
        QApplication::processEvents();
        const QImage image = grab().toImage();
        return !image.isNull() && image.save(target.filePath(name));
    };
    const auto setSearchText = [this](const QString& text) {
        if (m_libraryPanel) {
            if (auto* search = m_libraryPanel->findChild<QLineEdit*>(QStringLiteral("librarySearchEdit")))
                search->setText(text);
        }
        QApplication::processEvents();
    };
    QTemporaryDir temporary(QDir::tempPath() + "/eda-cases-XXXXXX");
    if (!temporary.isValid() || !m_libraryService)
        return false;
    // 清掉上次可能残留的演示封装，保证重复运行结果一致。
    m_libraryService->remove(QStringLiteral("tc01a_demo"));
    m_libraryService->remove(QStringLiteral("tc03_demo"));
    refreshLibrary();

    // TC-09：4 个实例从重叠位置自动摆放为 2×2 规则网格。
    {
        eda::Board board = emptyBoardTemplate();
        board.instances = {
            {QStringLiteral("U1"), QStringLiteral("example"), QPointF(420, 380), 0.0, eda::BoardSide::Top},
            {QStringLiteral("U2"), QStringLiteral("example"), QPointF(500, 420), 0.0, eda::BoardSide::Top},
            {QStringLiteral("U3"), QStringLiteral("example"), QPointF(460, 470), 0.0, eda::BoardSide::Top},
            {QStringLiteral("U4"), QStringLiteral("example"), QPointF(540, 500), 0.0, eda::BoardSide::Top},
        };
        board.nets.clear();
        m_document.installBoard(board);
        setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
        if (m_selectModeAction)
            m_selectModeAction->setChecked(true);
        m_canvas->fitToView();
        statusBar()->showMessage(tr("TC-09：自动摆放前，4 个实例位置重叠"), 4000);
        if (!save(QStringLiteral("tc-09-layout-before.png")))
            return false;
        if (auto* place = findChild<QAction*>(QStringLiteral("placeToolAction"))) {
            place->trigger();
            if (m_canvas->tool())
                m_canvas->tool()->mousePress({QPointF(400, 300), Qt::LeftButton});
        }
        m_canvas->clearTool();
        m_canvas->fitToView();
        statusBar()->showMessage(tr("TC-09：自动摆放后，4 个实例按 2×2 网格排列"), 4000);
        if (!save(QStringLiteral("tc-09-layout-after.png")))
            return false;
        m_document.markClean();
    }

    // TC-10：封装模式添加安装孔（125 mil、非金属化、禁布 50 mil）。
    {
        newFootprint();
        addHole();
        m_canvas->fitToView();
        if (!save(QStringLiteral("tc-10-mounting-hole.png")))
            return false;
    }

    // TC-01A：五种丝印图元 + 焊盘/引脚，保存 .fp、导入库并重新打开。
    {
        const eda::Footprint primitives = casePrimitiveFootprint(10.0);
        m_document.installFootprint(primitives);
        const QString savedPath = temporary.filePath(QStringLiteral("tc01a_demo.fp"));
        m_document.setFilePath(savedPath);
        setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
        if (m_selectModeAction)
            m_selectModeAction->setChecked(true);
        if (m_propertyDock) {
            m_propertyDock->show();
            m_propertyDock->raise();
        }
        m_canvas->fitToView();
        statusBar()->showMessage(tr("TC-01A：新建封装中的五种丝印图元、焊盘与引脚"), 4000);
        if (!save(QStringLiteral("tc-01a-primitives.png")))
            return false;
        if (!primitives.pads.isEmpty()) {
            m_document.setSelection({ObjectRef{ObjectType::Pad, primitives.pads.first().id, {}, 0}});
            QApplication::processEvents();
            if (auto* scroll = findChild<QScrollArea*>(QStringLiteral("propertyScrollArea"))) {
                scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
                QApplication::processEvents();
            }
            if (!save(QStringLiteral("tc-01a-pad-properties.png")))
                return false;
        }
        m_document.setSelection({});
        if (auto* scroll = findChild<QScrollArea*>(QStringLiteral("propertyScrollArea"))) {
            scroll->verticalScrollBar()->setValue(0);
            QApplication::processEvents();
        }
        if (m_validationService && !m_validationService->validateFootprint(m_document.footprintData()).isEmpty())
            return false;
        QTimer::singleShot(0, this, [this]() {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                box->accept();
        });
        m_saveAction->trigger();
        if (!m_document.isClean())
            return false;
        QStringList headerLines;
        QFile file(savedPath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return false;
        QTextStream reader(&file);
        while (!reader.atEnd() && headerLines.size() < 14)
            headerLines.append(reader.readLine());
        if (!saveTextImage(target.filePath(QStringLiteral("tc-01a-fp-header.png")),
                           QStringLiteral("tc01a_demo.fp — EDA-FP 1 文件头与记录"), headerLines))
            return false;
        const eda::Status imported = m_libraryService->importFile(savedPath);
        if (!imported.ok)
            return false;
        refreshLibrary();
        setSearchText(QString());
        if (!save(QStringLiteral("tc-01a-library-imported.png")))
            return false;
        const auto loaded = eda::loadFootprint(savedPath);
        if (!loaded.status.ok || !loaded.value.has_value())
            return false;
        m_document.installFootprint(*loaded.value, savedPath);
        m_canvas->fitToView();
        statusBar()->showMessage(tr("已打开 %1").arg(QFileInfo(savedPath).fileName()), 4000);
        if (!save(QStringLiteral("tc-01a-reloaded.png")))
            return false;
        for (double width : {10.0, 15.0}) {
            m_document.installFootprint(silkWidthFootprint(width));
            setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
            m_canvas->fitToView();
            statusBar()->showMessage(tr("丝印线宽 %1 mil（创建时设定）").arg(width, 0, 'f', 0), 4000);
            const QString name = width < 12.0 ? QStringLiteral("tc-01a-silk-10.png")
                                              : QStringLiteral("tc-01a-silk-15.png");
            if (!save(name))
                return false;
        }
        m_libraryService->remove(QStringLiteral("tc01a_demo"));
        refreshLibrary();
    }

    // TC-03：库筛选、导入、删除取消与确认。
    {
        m_document.installFootprint(eda::exampleFootprint());
        setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
        if (m_selectModeAction)
            m_selectModeAction->setChecked(true);
        m_canvas->fitToView();
        setSearchText(QString());
        if (!m_libraryService->save(casePrimitiveFootprint(10.0, QStringLiteral("tc03_demo"),
                                                          QStringLiteral("TC-03 库演示")))
                 .ok)
            return false;
        refreshLibrary();
        setSearchText(QStringLiteral("TC"));
        statusBar()->showMessage(tr("TC-03：筛选词 TC，只显示名称匹配的封装"), 4000);
        if (!save(QStringLiteral("tc-03-library-filter.png")))
            return false;
        setSearchText(QString());
        statusBar()->showMessage(tr("TC-03：保存并导入 tc03_demo 后的库列表"), 4000);
        if (!save(QStringLiteral("tc-03-library-import.png")))
            return false;

        bool captured = false;
        QTimer::singleShot(0, this, [&]() {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) {
                qWarning("TC-03: delete confirmation dialog did not appear");
                return;
            }
            QApplication::processEvents();
            const QImage image = box->grab().toImage();
            captured = !image.isNull() && image.save(target.filePath(QStringLiteral("tc-03-delete-cancel.png")));
            if (auto* button = box->button(QMessageBox::No))
                button->click();
            else
                box->reject();
        });
        deleteLibraryFootprint(QStringLiteral("tc03_demo"));
        if (!captured)
            return false;
        statusBar()->showMessage(tr("TC-03：取消删除，tc03_demo 仍在库中"), 4000);
        if (!save(QStringLiteral("tc-03-library-after-cancel.png")))
            return false;

        captured = false;
        QTimer::singleShot(0, this, [&]() {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) {
                qWarning("TC-03: delete confirmation dialog did not appear");
                return;
            }
            QApplication::processEvents();
            const QImage image = box->grab().toImage();
            captured = !image.isNull() && image.save(target.filePath(QStringLiteral("tc-03-delete-confirm.png")));
            if (auto* button = box->button(QMessageBox::Yes))
                button->click();
            else
                box->accept();
        });
        deleteLibraryFootprint(QStringLiteral("tc03_demo"));
        if (!captured)
            return false;
        setSearchText(QStringLiteral("tc03"));
        statusBar()->showMessage(tr("TC-03：确认删除后筛选 tc03 为空"), 4000);
        if (!save(QStringLiteral("tc-03-library-deleted.png")))
            return false;
        setSearchText(QString());
    }
    return true;
}

void MainWindow::applyStyle() {
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget {
            color: #26343B;
            font-family: "Segoe UI", "Microsoft YaHei UI";
            font-size: 12px;
        }
        QMainWindow { background: #E5E8E8; }
        QToolBar {
            background: #F4F6F6;
            border: none;
            border-bottom: 1px solid #C9CFD1;
            padding: 4px 8px;
            spacing: 3px;
        }
        QToolBar::separator {
            background: #C9CFD1;
            width: 1px;
            margin: 5px 7px;
        }
        QToolButton {
            background: transparent;
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 5px;
        }
        QToolButton:hover { background: #E2E7E8; border-color: #C9D0D2; }
        QToolButton:checked { background: #D9E7E8; border-color: #7EA4A8; }
        QToolButton:pressed { background: #CBD9DB; }
        QDockWidget {
            titlebar-close-icon: none;
            titlebar-normal-icon: none;
            font-weight: 600;
        }
        QDockWidget::title {
            background: #EDF0F0;
            border-bottom: 1px solid #C9CFD1;
            padding: 7px 9px;
            text-align: left;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
            background: #FFFFFF;
            border: 1px solid #BEC7CA;
            border-radius: 3px;
            min-height: 25px;
            padding: 1px 5px;
            selection-background-color: #2A6F79;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: #2A6F79;
        }
        QPushButton {
            background: #2E5868;
            color: #FFFFFF;
            border: none;
            border-radius: 4px;
            min-height: 28px;
            padding: 2px 12px;
        }
        QPushButton:hover { background: #396C7E; }
        QPushButton:disabled { background: #BCC5C8; color: #F1F3F3; }
        QGroupBox {
            border: 1px solid #CFD5D6;
            border-radius: 4px;
            margin-top: 10px;
            padding-top: 8px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 8px;
            padding: 0 4px;
        }
        QTreeWidget, QListWidget {
            background: #FBFCFB;
            border: 1px solid #D1D7D8;
            alternate-background-color: #F3F5F4;
            outline: none;
        }
        QTreeWidget::item, QListWidget::item { min-height: 25px; }
        QTreeWidget::item:selected, QListWidget::item:selected {
            background: #D8E7E8;
            color: #203A43;
        }
        QStatusBar {
            background: #EEF1F1;
            border-top: 1px solid #C9CFD1;
        }
        QStatusBar QLabel {
            color: #5C686E;
            padding: 0 8px;
        }
        QMenuBar { background: #F4F6F6; }
        QMenuBar::item { padding: 5px 9px; background: transparent; }
        QMenuBar::item:selected { background: #E0E5E6; }
        QMenu {
            background: #FBFCFB;
            border: 1px solid #C5CCCE;
            padding: 4px;
        }
        QMenu::item { padding: 6px 28px 6px 24px; }
        QMenu::item:selected { background: #D8E7E8; }
    )"));
}

void MainWindow::createActions() {
    m_undoAction = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), tr("撤销"), this);
    m_undoAction->setObjectName(QStringLiteral("undoAction"));
    m_undoAction->setShortcut(QKeySequence::Undo);
    m_undoAction->setEnabled(false);

    m_redoAction = new QAction(style()->standardIcon(QStyle::SP_ArrowForward), tr("重做"), this);
    m_redoAction->setObjectName(QStringLiteral("redoAction"));
    m_redoAction->setShortcut(QKeySequence::Redo);
    m_redoAction->setEnabled(false);

    m_saveAction = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton), tr("保存"), this);
    m_saveAction->setObjectName(QStringLiteral("saveAction"));
    m_saveAction->setShortcut(QKeySequence::Save);

    auto* newAction = new QAction(style()->standardIcon(QStyle::SP_FileIcon), tr("新建"), this);
    newAction->setObjectName(QStringLiteral("newAction"));
    newAction->setShortcut(QKeySequence::New);
    auto* openAction = new QAction(style()->standardIcon(QStyle::SP_DialogOpenButton), tr("打开"), this);
    openAction->setObjectName(QStringLiteral("openAction"));
    openAction->setShortcut(QKeySequence::Open);
    auto* saveAsAction = new QAction(tr("另存为"), this);
    saveAsAction->setObjectName(QStringLiteral("saveAsAction"));
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    auto* exampleAction = new QAction(tr("打开示例封装"), this);
    exampleAction->setObjectName(QStringLiteral("exampleAction"));
    auto* exampleBoardAction = new QAction(tr("打开 PCB 示例"), this);
    exampleBoardAction->setObjectName(QStringLiteral("exampleBoardAction"));
    auto* importNetlistAction = new QAction(tr("导入网表"), this);
    importNetlistAction->setObjectName(QStringLiteral("importNetlistAction"));
    auto* exitAction = new QAction(tr("退出"), this);
    exitAction->setObjectName(QStringLiteral("exitAction"));
    exitAction->setShortcut(QKeySequence::Quit);

    connect(newAction, &QAction::triggered, this, &MainWindow::newFootprint);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFootprint);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::saveFootprint);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFootprintAs);
    connect(exampleAction, &QAction::triggered, this, [this] {
        if (maybeSave())
            loadExampleFootprint();
    });
    connect(exampleBoardAction, &QAction::triggered, this, [this] {
        if (maybeSave())
            loadExampleBoard();
    });
    connect(importNetlistAction, &QAction::triggered, this, &MainWindow::importNetlist);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto* deleteAction = new QAction(style()->standardIcon(QStyle::SP_TrashIcon), tr("删除选中对象"), this);
    deleteAction->setObjectName(QStringLiteral("deleteAction"));
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::deleteSelection);

    m_selectModeAction = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), tr("选择"), this);
    m_selectModeAction->setObjectName(QStringLiteral("selectModeAction"));
    m_selectModeAction->setCheckable(true);
    m_selectModeAction->setChecked(true);
    m_selectModeAction->setToolTip(tr("选择、框选和拖动焊盘"));

    auto* lineMode = new QAction(tr("丝印线"), this);
    lineMode->setObjectName(QStringLiteral("lineModeAction"));
    lineMode->setCheckable(true);
    lineMode->setToolTip(tr("拖动绘制丝印线"));
    auto* rectMode = new QAction(tr("丝印矩形"), this);
    rectMode->setObjectName(QStringLiteral("rectModeAction"));
    rectMode->setCheckable(true);
    rectMode->setToolTip(tr("拖动绘制丝印矩形"));
    auto* polygonMode = new QAction(tr("丝印多边形"), this);
    polygonMode->setObjectName(QStringLiteral("polygonModeAction"));
    polygonMode->setCheckable(true);
    polygonMode->setToolTip(tr("单击添加顶点，右键或双击完成"));

    m_modeGroup = new QActionGroup(this);
    m_modeGroup->setExclusive(true);
    m_modeGroup->addAction(m_selectModeAction);
    m_modeGroup->addAction(lineMode);
    m_modeGroup->addAction(rectMode);
    m_modeGroup->addAction(polygonMode);
    m_footprintOnlyActions << lineMode << rectMode << polygonMode;

    auto addTemplateAction = [this](const QString& label, const QString& objectName, auto maker) {
        auto* action = new QAction(label, this);
        action->setObjectName(objectName);
        connect(action, &QAction::triggered, this, [this, maker] {
            if (!maybeSave())
                return;
            const auto made = maker();
            if (!made.status.ok || !made.value.has_value()) {
                QMessageBox::critical(this, tr("模板新建失败"), made.status.message);
                return;
            }
            m_document.installFootprint(*made.value);
            setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
            m_selectModeAction->setChecked(true);
            m_canvas->fitToView();
            statusBar()->showMessage(tr("已从模板新建封装 %1").arg(made.value->id), 4000);
        });
        m_footprintOnlyActions.append(action);
        return action;
    };
    addTemplateAction(tr("DIP-8 模板"), QStringLiteral("templateDip8Action"), [] { return eda::makeDip8Footprint(); });
    addTemplateAction(tr("DIP-16 模板"), QStringLiteral("templateDip16Action"), [] { return eda::makeDip16Footprint(); });
    addTemplateAction(tr("RAD-0.1 模板"), QStringLiteral("templateRadAction"), [] { return eda::makeRad01Footprint(); });
    addTemplateAction(tr("AXIAL-0.4 模板"), QStringLiteral("templateAxialAction"), [] { return eda::makeAxial04Footprint(); });

    auto addBoardTool = [this](const QString& label, const QString& name, auto factory) {
        auto* action = new QAction(label, this);
        action->setObjectName(name);
        action->setCheckable(true);
        m_modeGroup->addAction(action);
        m_boardOnlyActions.append(action);
        connect(action, &QAction::triggered, this, [this, factory] {
            if (m_document.board())
                m_canvas->setTool(factory());
        });
        return action;
    };
    const auto boardResolver = [this](const QString& id) -> eda::Result<eda::Footprint> {
        if (!m_libraryService)
            return {eda::Status::failure(tr("未注入元件库服务")), std::nullopt};
        return m_libraryService->load(id);
    };
    addBoardTool(tr("自动摆放"), QStringLiteral("placeToolAction"), [this, boardResolver] {
        return std::make_unique<PlaceTool>(boardResolver);
    })->setToolTip(tr("单击指定元件阵列的左上角；选中实例时只摆放选中实例"));
    addBoardTool(tr("正交走线"), QStringLiteral("routeToolAction"), [this, boardResolver] {
        return std::make_unique<RouteTool>(m_routeMode, boardResolver);
    })->setToolTip(tr("连续单击添加线段，V 放置过孔，Enter 或右键完成，Esc 取消；起点在焊盘上时自动继承网络"));
    addBoardTool(tr("放置过孔"), QStringLiteral("addViaAction"), [boardResolver] {
        return std::make_unique<ViaTool>(boardResolver);
    })->setToolTip(tr("在活动层与另一可见铜层之间放置过孔；单击焊盘时继承其网络"));
    addBoardTool(tr("覆铜区域"), QStringLiteral("pourToolAction"), [] {
        return std::make_unique<PourTool>();
    })->setToolTip(tr("单击添加顶点，右键或 Enter 完成，Esc 取消"));

    m_drcAction = new QAction(tr("设计规则检查"), this);
    m_drcAction->setObjectName(QStringLiteral("drcAction"));
    m_drcAction->setShortcut(QKeySequence(Qt::Key_F8));
    m_connectivityAction = new QAction(tr("连通检查"), this);
    m_connectivityAction->setObjectName(QStringLiteral("connectivityAction"));
    m_connectivityAction->setShortcut(QKeySequence(Qt::Key_F9));
    m_boardOnlyActions << m_drcAction << m_connectivityAction;
    connect(m_drcAction, &QAction::triggered, this, &MainWindow::runDrcCheck);
    connect(m_connectivityAction, &QAction::triggered, this, &MainWindow::runConnectivityCheck);

    m_routeModeGroup = new QActionGroup(this);
    m_routeModeGroup->setExclusive(true);
    struct RouteModeAction {
        eda::OrthoMode mode;
        QString label;
        QString name;
        QString shortcut;
    };
    const QVector<RouteModeAction> routeModes{
        {eda::OrthoMode::HV, tr("HV 先横后竖"), QStringLiteral("routeModeHvAction"), QStringLiteral("Alt+1")},
        {eda::OrthoMode::VH, tr("VH 先竖后横"), QStringLiteral("routeModeVhAction"), QStringLiteral("Alt+2")},
        {eda::OrthoMode::Z_H, tr("Z_H 横向双拐"), QStringLiteral("routeModeZhAction"), QStringLiteral("Alt+3")},
        {eda::OrthoMode::Z_V, tr("Z_V 纵向双拐"), QStringLiteral("routeModeZvAction"), QStringLiteral("Alt+4")},
    };
    for (const RouteModeAction& entry : routeModes) {
        auto* action = new QAction(entry.label, this);
        action->setObjectName(entry.name);
        action->setCheckable(true);
        action->setShortcut(QKeySequence(entry.shortcut));
        action->setToolTip(tr("%1（快捷键 %2）").arg(entry.label, entry.shortcut));
        m_routeModeGroup->addAction(action);
        m_routeModeActions.append(action);
        m_boardOnlyActions.append(action);
        if (entry.mode == m_routeMode)
            action->setChecked(true);
        connect(action, &QAction::triggered, this, [this, mode = entry.mode, label = entry.label] {
            m_routeMode = mode;
            if (auto* route = dynamic_cast<RouteTool*>(m_canvas->tool()))
                route->setOrthoMode(mode);
            statusBar()->showMessage(tr("布线模式：%1").arg(label), 3000);
        });
    }

    connect(m_selectModeAction, &QAction::triggered, this,
            [this] { setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select)); });
    connect(lineMode, &QAction::triggered, this,
            [this] { setEditorMode(static_cast<int>(CanvasWidget::EditorMode::AddSilkLine)); });
    connect(rectMode, &QAction::triggered, this,
            [this] { setEditorMode(static_cast<int>(CanvasWidget::EditorMode::AddSilkRectangle)); });
    connect(polygonMode, &QAction::triggered, this,
            [this] { setEditorMode(static_cast<int>(CanvasWidget::EditorMode::AddSilkPolygon)); });

    auto* addPadAction = new QAction(tr("添加焊盘"), this);
    addPadAction->setObjectName(QStringLiteral("addPadAction"));
    addPadAction->setShortcut(QKeySequence(Qt::Key_P));
    auto* addPinAction = new QAction(tr("添加引脚"), this);
    addPinAction->setObjectName(QStringLiteral("addPinAction"));
    auto* addHoleAction = new QAction(tr("添加安装孔"), this);
    addHoleAction->setObjectName(QStringLiteral("addHoleAction"));
    auto* addArcAction = new QAction(tr("添加丝印圆弧"), this);
    addArcAction->setObjectName(QStringLiteral("addArcAction"));
    auto* addTextAction = new QAction(tr("添加丝印文字"), this);
    addTextAction->setObjectName(QStringLiteral("addTextAction"));
    connect(addPadAction, &QAction::triggered, this, &MainWindow::addPad);
    connect(addPinAction, &QAction::triggered, this, &MainWindow::addPin);
    connect(addHoleAction, &QAction::triggered, this, &MainWindow::addHole);
    connect(addArcAction, &QAction::triggered, this, &MainWindow::addSilkArc);
    connect(addTextAction, &QAction::triggered, this,
            [this] { addSilkText(m_canvas->screenToWorld(m_canvas->canvasViewport().center())); });
    m_footprintOnlyActions << addPadAction << addPinAction << addHoleAction << addArcAction << addTextAction;

    auto* zoomInAction = new QAction(style()->standardIcon(QStyle::SP_ArrowUp), tr("放大"), this);
    zoomInAction->setShortcut(QKeySequence::ZoomIn);
    auto* zoomOutAction = new QAction(style()->standardIcon(QStyle::SP_ArrowDown), tr("缩小"), this);
    zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    auto* fitAction = new QAction(tr("适合窗口"), this);
    fitAction->setObjectName(QStringLiteral("fitAction"));
    fitAction->setShortcut(QKeySequence(Qt::Key_F));
    m_snapAction = new QAction(tr("网格吸附"), this);
    m_snapAction->setObjectName(QStringLiteral("snapAction"));
    m_snapAction->setCheckable(true);
    m_snapAction->setChecked(true);
    auto* rulerAction = new QAction(tr("显示标尺"), this);
    rulerAction->setCheckable(true);
    rulerAction->setChecked(true);
    connect(zoomInAction, &QAction::triggered, m_canvas, &CanvasWidget::zoomIn);
    connect(zoomOutAction, &QAction::triggered, m_canvas, &CanvasWidget::zoomOut);
    connect(fitAction, &QAction::triggered, m_canvas, &CanvasWidget::fitToView);
    connect(m_snapAction, &QAction::toggled, this, [this](bool checked) { m_document.setSnapEnabled(checked); });
    connect(rulerAction, &QAction::toggled, m_canvas, &CanvasWidget::setRulersVisible);

    auto* aboutAction = new QAction(tr("关于"), this);
    connect(aboutAction, &QAction::triggered, this, [this] {
        QMessageBox::about(this, tr("关于 EDA-Shiyan"),
                           tr("EDA 软件设计 I\n实验一封装编辑器 · B 图形与交互模块\n\n"
                              "Qt 6 Widgets / QPainter / C++17"));
    });

    m_undoAction->setProperty("menuText", tr("撤销"));
    m_redoAction->setProperty("menuText", tr("重做"));
}

void MainWindow::createToolBar() {
    auto* toolbar = addToolBar(tr("主工具栏"));
    toolbar->setObjectName(QStringLiteral("mainToolBar"));
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(18, 18));
    toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    auto findAction = [this](const QString& name) { return findChild<QAction*>(name); };
    toolbar->addAction(findAction(QStringLiteral("newAction")));
    toolbar->addAction(findAction(QStringLiteral("openAction")));
    toolbar->addAction(m_saveAction);
    toolbar->addSeparator();
    toolbar->addAction(m_undoAction);
    toolbar->addAction(m_redoAction);
    toolbar->addAction(findAction(QStringLiteral("deleteAction")));
    toolbar->addSeparator();
    toolbar->addAction(m_selectModeAction);
    toolbar->addAction(findAction(QStringLiteral("lineModeAction")));
    toolbar->addAction(findAction(QStringLiteral("rectModeAction")));
    toolbar->addAction(findAction(QStringLiteral("polygonModeAction")));
    for (auto* action : m_boardOnlyActions)
        toolbar->addAction(action);
    toolbar->addSeparator();
    toolbar->addAction(findAction(QStringLiteral("addPadAction")));
    toolbar->addAction(findAction(QStringLiteral("addPinAction")));
    toolbar->addAction(findAction(QStringLiteral("addHoleAction")));
    toolbar->addSeparator();
    toolbar->addAction(findAction(QStringLiteral("fitAction")));
    toolbar->addAction(m_snapAction);

    for (auto* action : toolbar->actions()) {
        if (!action->icon().isNull())
            continue;
        if (auto* button = qobject_cast<QToolButton*>(toolbar->widgetForAction(action)))
            button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    }
}

void MainWindow::createDockPanels() {
    m_libraryPanel = new LibraryPanel(this);
    m_libraryPanel->setObjectName(QStringLiteral("libraryPanel"));
    m_libraryDock = new QDockWidget(tr("元件库"), this);
    m_libraryDock->setObjectName(QStringLiteral("libraryDock"));
    m_libraryDock->setWidget(m_libraryPanel);
    m_libraryDock->setMinimumWidth(230);
    addDockWidget(Qt::LeftDockWidgetArea, m_libraryDock);

    m_propertyPanel = new PropertyPanel(this);
    m_propertyPanel->setObjectName(QStringLiteral("propertyPanel"));
    m_propertyDock = new QDockWidget(tr("属性"), this);
    m_propertyDock->setObjectName(QStringLiteral("propertyDock"));
    auto* propertyScroll = new QScrollArea(m_propertyDock);
    propertyScroll->setObjectName(QStringLiteral("propertyScrollArea"));
    propertyScroll->setWidgetResizable(true);
    propertyScroll->setFrameShape(QFrame::NoFrame);
    propertyScroll->setWidget(m_propertyPanel);
    m_propertyDock->setWidget(propertyScroll);
    m_propertyDock->setMinimumWidth(270);
    addDockWidget(Qt::RightDockWidgetArea, m_propertyDock);

    m_layerPanel = new LayerPanel(this);
    m_layerPanel->setObjectName(QStringLiteral("layerPanel"));
    m_layerDock = new QDockWidget(tr("层"), this);
    m_layerDock->setObjectName(QStringLiteral("layerDock"));
    m_layerDock->setWidget(m_layerPanel);
    m_layerDock->setMinimumWidth(240);
    addDockWidget(Qt::RightDockWidgetArea, m_layerDock);
    splitDockWidget(m_propertyDock, m_layerDock, Qt::Vertical);

    m_analysisPanel = new AnalysisPanel(this);
    m_analysisPanel->setObjectName(QStringLiteral("analysisPanel"));
    m_analysisDock = new QDockWidget(tr("分析与检查"), this);
    m_analysisDock->setObjectName(QStringLiteral("analysisDock"));
    m_analysisDock->setWidget(m_analysisPanel);
    m_analysisDock->setMinimumWidth(280);
    addDockWidget(Qt::RightDockWidgetArea, m_analysisDock);
    tabifyDockWidget(m_layerDock, m_analysisDock);

    m_propertyPanel->setDocumentContext(&m_document);
    m_layerPanel->setDocumentContext(&m_document);
    m_libraryPanel->setService(m_libraryService);
    if (m_layerService)
        m_layerService->setDocumentContext(&m_document);
    m_layerPanel->setService(m_layerService);
}

void MainWindow::createStatusBar() {
    m_cursorLabel = new QLabel(tr("X 0.000   Y 0.000 mil"), this);
    m_cursorLabel->setObjectName(QStringLiteral("cursorLabel"));
    m_cursorLabel->setMinimumWidth(195);
    m_zoomLabel = new QLabel(tr("缩放 100%"), this);
    m_zoomLabel->setObjectName(QStringLiteral("zoomLabel"));
    m_zoomLabel->setMinimumWidth(95);
    m_selectionLabel = new QLabel(tr("未选择"), this);
    m_selectionLabel->setObjectName(QStringLiteral("selectionLabel"));
    m_selectionLabel->setMinimumWidth(80);
    statusBar()->addPermanentWidget(m_cursorLabel);
    statusBar()->addPermanentWidget(m_zoomLabel);
    statusBar()->addPermanentWidget(m_selectionLabel);
    statusBar()->showMessage(tr("就绪"));
}

void MainWindow::createMenus() {
    auto* fileMenu = menuBar()->addMenu(tr("文件"));
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("newAction")));
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("openAction")));
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("saveAsAction")));
    fileMenu->addSeparator();
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("exampleAction")));
    auto* templateMenu = fileMenu->addMenu(tr("从模板新建"));
    templateMenu->addAction(findChild<QAction*>(QStringLiteral("templateDip8Action")));
    templateMenu->addAction(findChild<QAction*>(QStringLiteral("templateDip16Action")));
    templateMenu->addAction(findChild<QAction*>(QStringLiteral("templateRadAction")));
    templateMenu->addAction(findChild<QAction*>(QStringLiteral("templateAxialAction")));
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("exampleBoardAction")));
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("importNetlistAction")));
    fileMenu->addSeparator();
    fileMenu->addAction(findChild<QAction*>(QStringLiteral("exitAction")));

    auto* editMenu = menuBar()->addMenu(tr("编辑"));
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addSeparator();
    editMenu->addAction(findChild<QAction*>(QStringLiteral("deleteAction")));

    auto* insertMenu = menuBar()->addMenu(tr("插入"));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("addPadAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("addPinAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("addHoleAction")));
    insertMenu->addSeparator();
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("lineModeAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("rectModeAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("polygonModeAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("addArcAction")));
    insertMenu->addAction(findChild<QAction*>(QStringLiteral("addTextAction")));

    auto* viewMenu = menuBar()->addMenu(tr("视图"));
    viewMenu->addAction(m_libraryDock->toggleViewAction());
    viewMenu->addAction(m_propertyDock->toggleViewAction());
    viewMenu->addAction(m_layerDock->toggleViewAction());
    viewMenu->addSeparator();
    viewMenu->addAction(findChild<QAction*>(QStringLiteral("fitAction")));
    viewMenu->addAction(m_snapAction);

    auto* designMenu = menuBar()->addMenu(tr("设计"));
    designMenu->addAction(findChild<QAction*>(QStringLiteral("placeToolAction")));
    designMenu->addAction(findChild<QAction*>(QStringLiteral("routeToolAction")));
    auto* routeModeMenu = designMenu->addMenu(tr("布线模式"));
    for (auto* action : m_routeModeActions)
        routeModeMenu->addAction(action);
    designMenu->addAction(findChild<QAction*>(QStringLiteral("addViaAction")));
    designMenu->addAction(findChild<QAction*>(QStringLiteral("pourToolAction")));
    designMenu->addSeparator();
    designMenu->addAction(m_drcAction);
    designMenu->addAction(m_connectivityAction);

    auto* helpMenu = menuBar()->addMenu(tr("帮助"));
    helpMenu->addAction(tr("关于"), this, [this] {
        QMessageBox::about(this, tr("关于 EDA-Shiyan"), tr("EDA 软件设计 I\n实验一封装编辑器 · B 图形与交互模块"));
    });
}

void MainWindow::connectSignals() {
    connect(m_libraryPanel, &LibraryPanel::openRequested, this, &MainWindow::openLibraryFootprint);
    connect(m_libraryPanel, &LibraryPanel::importRequested, this, &MainWindow::importFootprint);
    connect(m_libraryPanel, &LibraryPanel::deleteRequested, this, &MainWindow::deleteLibraryFootprint);
    connect(m_libraryPanel, &LibraryPanel::statusMessageRequested, this,
            [this](const QString& message) { statusBar()->showMessage(message, 5000); });
    connect(m_layerPanel, &LayerPanel::statusMessageRequested, this,
            [this](const QString& message) { statusBar()->showMessage(message, 5000); });
    connect(m_propertyPanel, &PropertyPanel::padEditRequested, this, &MainWindow::applyPadEdit);
    connect(m_propertyPanel, &PropertyPanel::instanceEditRequested, this, &MainWindow::applyInstanceEdit);
    connect(m_propertyPanel, &PropertyPanel::pourEditRequested, this, &MainWindow::applyPourEdit);
    connect(m_layerPanel, &LayerPanel::activeLayerRequested, &m_document, &Document::setActiveLayer);
    connect(m_layerPanel, &LayerPanel::layerVisibilityRequested, &m_document, &Document::setLayerVisible);
    connect(m_layerPanel, &LayerPanel::addGroupRequested, this, &MainWindow::addLayerGroup);
    connect(m_layerPanel, &LayerPanel::removeGroupRequested, this, &MainWindow::removeLayerGroup);
    connect(m_layerPanel, &LayerPanel::editGroupRequested, this, &MainWindow::editLayerGroup);
    connect(m_layerPanel, &LayerPanel::addLayerRequested, this, &MainWindow::addBoardLayer);
    connect(m_layerPanel, &LayerPanel::removeLayerRequested, this, &MainWindow::removeBoardLayer);
    connect(m_layerPanel, &LayerPanel::editLayerRequested, this, &MainWindow::editBoardLayer);
    connect(m_analysisPanel, &AnalysisPanel::objectActivated, this, &MainWindow::selectAnalysisObject);
    connect(m_canvas, &CanvasWidget::footprintEditRequested, this, &MainWindow::applyEdit);
    connect(m_canvas, &CanvasWidget::boardEditRequested, this, &MainWindow::applyBoardEdit);
    connect(m_canvas, &CanvasWidget::textPlacementRequested, this, &MainWindow::addSilkText);
    connect(m_canvas, &CanvasWidget::deleteSelectionRequested, this, &MainWindow::deleteSelection);
    connect(m_canvas, &CanvasWidget::cursorWorldPositionChanged, this, [this](const QPointF& point) {
        m_cursorLabel->setText(tr("X %1   Y %2 mil").arg(point.x(), 0, 'f', 3).arg(point.y(), 0, 'f', 3));
    });
    connect(m_canvas, &CanvasWidget::zoomChanged, this, [this](double scale) {
        m_zoomLabel->setText(tr("缩放 %1%").arg(static_cast<int>(std::round(scale * 100.0 / 2.4))));
    });
    connect(m_canvas, &CanvasWidget::editorModeChanged, this, [this](CanvasWidget::EditorMode mode) {
        QString actionName;
        switch (mode) {
        case CanvasWidget::EditorMode::Select:
            actionName = QStringLiteral("selectModeAction");
            break;
        case CanvasWidget::EditorMode::AddSilkLine:
            actionName = QStringLiteral("lineModeAction");
            break;
        case CanvasWidget::EditorMode::AddSilkRectangle:
            actionName = QStringLiteral("rectModeAction");
            break;
        case CanvasWidget::EditorMode::AddSilkPolygon:
            actionName = QStringLiteral("polygonModeAction");
            break;
        case CanvasWidget::EditorMode::AddSilkText:
            break;
        }
        if (!actionName.isEmpty()) {
            if (auto* action = findChild<QAction*>(actionName))
                action->setChecked(true);
        }
    });
    connect(m_canvas, &CanvasWidget::selectionCountChanged, this, [this](int) { updateSelectionLabel(); });
    connect(m_undoAction, &QAction::triggered, &m_document, &Document::undo);
    connect(m_redoAction, &QAction::triggered, &m_document, &Document::redo);
    connect(&m_document, &Document::undoAvailabilityChanged, this, [this](bool undo, bool redo) {
        m_undoAction->setEnabled(undo);
        m_redoAction->setEnabled(redo);
    });
    connect(&m_document, &Document::selectionChanged, this, &MainWindow::updateSelectionLabel);
    connect(&m_document, &Document::modelChanged, this, &MainWindow::updateTitle);
    connect(&m_document, &Document::documentPathChanged, this, [this](const QString&) { updateTitle(); });
    connect(&m_document, &Document::cleanChanged, this, [this](bool) { updateTitle(); });
    connect(&m_document, &Document::documentReset, this, [this] {
        m_selectModeAction->setChecked(true);
        setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
        updateDocumentModeActions();
        if (m_layerPanel)
            m_layerPanel->refresh();
    });
    connect(&m_document, &DocumentContext::statusMessageRequested, this,
            [this](const QString& text) { statusBar()->showMessage(text, 5000); });
    updateSelectionLabel();
    updateDocumentModeActions();
}

void MainWindow::newFootprint() {
    if (!maybeSave())
        return;
    m_document.installFootprint(blankFootprint());
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已新建封装"), 3000);
}

void MainWindow::openFootprint() {
    if (!maybeSave())
        return;
    const QString path =
        QFileDialog::getOpenFileName(this, tr("打开 EDA 文档"), QDir::homePath(),
                                     tr("EDA 文档 (*.fp *.brd);;EDA 封装 (*.fp);;EDA PCB (*.brd);;所有文件 (*)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().compare(QStringLiteral("brd"), Qt::CaseInsensitive) == 0) {
        openBoardFile(path);
        return;
    }
    auto loaded = eda::loadFootprint(path);
    if (!loaded.status.ok || !loaded.value.has_value()) {
        QMessageBox::critical(this, tr("打开失败"), loaded.status.message);
        return;
    }
    m_document.installFootprint(*loaded.value, path);
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已打开 %1").arg(QFileInfo(path).fileName()), 4000);
}

void MainWindow::openBoardFile(const QString& path) {
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("打开失败"), tr("未注入元件库服务"));
        return;
    }
    const auto loaded = eda::loadBoard(path, [this](const QString& id) { return m_libraryService->load(id); });
    if (!loaded.status.ok || !loaded.value.has_value()) {
        QMessageBox::critical(this, tr("打开失败"), loaded.status.message);
        return;
    }
    m_document.installBoard(*loaded.value, path);
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    m_selectModeAction->setChecked(true);
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已打开 %1").arg(QFileInfo(path).fileName()), 4000);
}

void MainWindow::importNetlist() {
    if (!maybeSave())
        return;
    const QString path =
        QFileDialog::getOpenFileName(this, tr("导入网表"), QDir::homePath(), tr("EDA 网表 (*.net);;所有文件 (*)"));
    if (!path.isEmpty())
        importNetlistFile(path);
}

void MainWindow::saveFootprint() {
    if (m_document.filePath().isEmpty()) {
        saveFootprintAs();
        return;
    }
    if (m_document.mode() == Document::Mode::Board) {
        saveBoardFile(m_document.filePath());
        return;
    }
    if (!validateBeforeSave())
        return;
    const auto saved = eda::saveFootprint(m_document.filePath(), m_document.footprintData());
    if (!saved.ok) {
        QMessageBox::critical(this, tr("保存失败"), saved.message);
        return;
    }
    m_document.markClean();
    statusBar()->showMessage(tr("已保存 %1").arg(QFileInfo(m_document.filePath()).fileName()), 4000);
    updateTitle();
}

void MainWindow::saveFootprintAs() {
    const bool boardMode = m_document.mode() == Document::Mode::Board;
    QString path = QFileDialog::getSaveFileName(this, boardMode ? tr("保存 PCB") : tr("保存封装"), QDir::homePath(),
                                                boardMode ? tr("EDA PCB (*.brd)") : tr("EDA 封装 (*.fp)"));
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += boardMode ? QStringLiteral(".brd") : QStringLiteral(".fp");
    if (boardMode) {
        saveBoardFile(path);
        return;
    }
    if (!validateBeforeSave())
        return;
    const auto saved = eda::saveFootprint(path, m_document.footprintData());
    if (!saved.ok) {
        QMessageBox::critical(this, tr("保存失败"), saved.message);
        return;
    }
    m_document.setFilePath(path);
    m_document.markClean();
    statusBar()->showMessage(tr("已保存 %1").arg(QFileInfo(path).fileName()), 4000);
    updateTitle();
}

void MainWindow::saveBoardFile(const QString& path) {
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("保存失败"), tr("未注入元件库服务"));
        return;
    }
    if (!validateBeforeSave())
        return;
    const auto saved =
        eda::saveBoard(path, m_document.boardData(), [this](const QString& id) { return m_libraryService->load(id); });
    if (!saved.ok) {
        QMessageBox::critical(this, tr("保存失败"), saved.message);
        return;
    }
    m_document.setFilePath(path);
    m_document.markClean();
    statusBar()->showMessage(tr("已保存 %1").arg(QFileInfo(path).fileName()), 4000);
    updateTitle();
}

bool MainWindow::maybeSave() {
    if (m_document.isClean())
        return true;
    const auto answer =
        QMessageBox::question(this, tr("未保存的更改"), tr("当前封装有未保存的更改，是否保存？"),
                              QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Cancel)
        return false;
    if (answer == QMessageBox::Save) {
        saveFootprint();
        return m_document.isClean();
    }
    return true;
}

void MainWindow::refreshLibrary() {
    if (!m_libraryService) {
        statusBar()->showMessage(tr("未注入元件库服务"), 5000);
        return;
    }
    m_libraryPanel->refresh();
}

void MainWindow::openLibraryFootprint(const QString& id) {
    if (id.isEmpty() || !maybeSave())
        return;
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("打开失败"), tr("未注入元件库服务"));
        return;
    }
    const auto loaded = m_libraryService->load(id);
    if (!loaded.status.ok || !loaded.value.has_value()) {
        QMessageBox::critical(this, tr("打开失败"), loaded.status.message);
        return;
    }
    m_document.installFootprint(*loaded.value);
    m_canvas->fitToView();
    statusBar()->showMessage(tr("已打开库封装 %1").arg(id), 4000);
}

void MainWindow::importFootprint() {
    const QString path =
        QFileDialog::getOpenFileName(this, tr("导入封装"), QDir::homePath(), tr("EDA 封装 (*.fp);;所有文件 (*)"));
    if (path.isEmpty())
        return;
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("导入失败"), tr("未注入元件库服务"));
        return;
    }
    const auto imported = m_libraryService->importFile(path);
    if (!imported.ok) {
        QMessageBox::critical(this, tr("导入失败"), imported.message);
        return;
    }
    refreshLibrary();
    statusBar()->showMessage(tr("已导入 %1").arg(QFileInfo(path).fileName()), 4000);
}

void MainWindow::deleteLibraryFootprint(const QString& id) {
    if (!m_libraryService) {
        QMessageBox::critical(this, tr("删除失败"), tr("未注入元件库服务"));
        return;
    }
    const auto answer =
        QMessageBox::question(this, tr("删除封装"), tr("确定从元件库删除“%1”吗？此操作不进入撤销栈。").arg(id),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    const auto removed = m_libraryService->remove(id);
    if (!removed.ok) {
        QMessageBox::critical(this, tr("删除失败"), removed.message);
        return;
    }
    refreshLibrary();
    statusBar()->showMessage(tr("已删除库封装 %1").arg(id), 4000);
}

bool MainWindow::validateBeforeSave() {
    QVector<ValidationIssue> issues;
    if (m_document.mode() == Document::Mode::Board) {
        if (m_validationService) {
            issues = m_validationService->validateBoard(m_document.boardData());
        } else {
            const auto structural = eda::validateBoardStructure(m_document.boardData());
            if (!structural.ok)
                issues.append({ValidationSeverity::Error, structural.message, eda::kInvalidId});
        }
    } else if (m_validationService) {
        issues = m_validationService->validateFootprint(m_document.footprintData());
    } else {
        const auto structural = eda::validateStructure(m_document.footprintData());
        if (!structural.ok)
            issues.append({ValidationSeverity::Error, structural.message, eda::kInvalidId});
    }

    QStringList errors;
    QStringList warnings;
    for (const auto& issue : issues) {
        const QString row = issue.padId == eda::kInvalidId ? QStringLiteral("• %1").arg(issue.message)
                                                           : tr("• 焊盘 %1：%2").arg(issue.padId).arg(issue.message);
        if (issue.severity == ValidationSeverity::Error)
            errors.append(row);
        else
            warnings.append(row);
    }

    if (!errors.isEmpty()) {
        QMessageBox::critical(this, tr("校验未通过"), tr("存在阻止保存的错误：\n\n%1").arg(errors.join('\n')));
        return false;
    }
    if (!warnings.isEmpty()) {
        const auto answer = QMessageBox::warning(
            this, tr("校验警告"), tr("校验发现以下警告：\n\n%1\n\n是否仍然保存？").arg(warnings.join('\n')),
            QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Save)
            return false;
    }
    return true;
}

void MainWindow::applyEdit(const eda::Footprint& before, const eda::Footprint& after, const QString& text) {
    auto* command = new ReplaceFootprintCommand(&m_document, before, after, text);
    const auto status = m_document.pushCommand(command);
    if (!status.ok) {
        QMessageBox::warning(this, tr("编辑失败"), status.message);
        return;
    }
    statusBar()->showMessage(text, 2200);
}

void MainWindow::applyBoardEdit(const eda::Board& before, const eda::Board& after, const QString& text) {
    auto* command = new ReplaceBoardCommand(&m_document, before, after, text);
    const auto status = m_document.pushCommand(command);
    if (!status.ok) {
        QMessageBox::warning(this, tr("编辑失败"), status.message);
        return;
    }
    statusBar()->showMessage(text, 2200);
}

bool MainWindow::applyLayerChange(const QString& text, const std::function<eda::Status(eda::Board&)>& action) {
    if (!m_document.board())
        return false;
    eda::Board before = m_document.boardData();
    eda::Board after = before;
    const eda::Status status = action(after);
    if (!status.ok) {
        QMessageBox::warning(this, tr("层操作失败"), status.message);
        return false;
    }
    const auto pushed =
        m_document.pushCommand(new ReplaceBoardCommand(&m_document, std::move(before), std::move(after), text));
    if (!pushed.ok) {
        QMessageBox::warning(this, tr("层操作失败"), pushed.message);
        return false;
    }
    statusBar()->showMessage(text, 2200);
    return true;
}

void MainWindow::addLayerGroup(const QString& name, int stackOrder) {
    applyLayerChange(tr("新增层组"), [&](eda::Board& board) {
        const auto added = eda::LayerService::addGroup(board, name, stackOrder);
        return added.status;
    });
}

void MainWindow::removeLayerGroup(eda::LayerGroupId id) {
    applyLayerChange(tr("删除层组"), [&](eda::Board& board) {
        return eda::LayerService::removeGroup(board, id);
    });
}

void MainWindow::editLayerGroup(eda::LayerGroupId id, const QString& name, int stackOrder) {
    applyLayerChange(tr("修改层组"), [&](eda::Board& board) {
        const auto found = std::find_if(board.groups.begin(), board.groups.end(),
                                        [&](const eda::LayerGroup& group) { return group.id == id; });
        if (found == board.groups.end())
            return eda::Status::failure(tr("未找到层组 %1").arg(id));
        if (found->name != name) {
            const eda::Status renamed = eda::LayerService::renameGroup(board, id, name);
            if (!renamed.ok)
                return renamed;
        }
        if (found->stackOrder != stackOrder) {
            const eda::Status ordered = eda::LayerService::setGroupStackOrder(board, id, stackOrder);
            if (!ordered.ok)
                return ordered;
        }
        return eda::Status::success();
    });
}

void MainWindow::addBoardLayer(eda::LayerGroupId groupId, const QString& name, int type, const QColor& color,
                               int stackOrder) {
    if (type < static_cast<int>(eda::BoardLayerType::Copper) ||
        type > static_cast<int>(eda::BoardLayerType::Outline)) {
        QMessageBox::warning(this, tr("层操作失败"), tr("层类型非法"));
        return;
    }
    applyLayerChange(tr("新增层"), [&](eda::Board& board) {
        const auto added = eda::LayerService::addLayer(board, groupId, name,
                                                       static_cast<eda::BoardLayerType>(type), color, stackOrder);
        return added.status;
    });
}

void MainWindow::removeBoardLayer(eda::LayerId id) {
    const bool active = m_document.activeLayer() == id;
    if (applyLayerChange(tr("删除层"), [&](eda::Board& board) {
            return eda::LayerService::removeLayer(board, id);
        }) &&
        active) {
        const auto copper = std::find_if(m_document.boardData().layers.begin(), m_document.boardData().layers.end(),
                                         [](const eda::BoardLayer& layer) {
                                             return layer.type == eda::BoardLayerType::Copper;
                                         });
        if (copper != m_document.boardData().layers.end())
            m_document.setActiveLayer(copper->id);
    }
}

void MainWindow::editBoardLayer(eda::LayerId id, const QString& name, const QColor& color, int stackOrder) {
    applyLayerChange(tr("修改层"), [&](eda::Board& board) {
        const auto found = std::find_if(board.layers.begin(), board.layers.end(),
                                        [&](const eda::BoardLayer& layer) { return layer.id == id; });
        if (found == board.layers.end())
            return eda::Status::failure(tr("未找到层 %1").arg(id));
        if (found->name != name) {
            const eda::Status renamed = eda::LayerService::renameLayer(board, id, name);
            if (!renamed.ok)
                return renamed;
        }
        if (found->color != color) {
            const eda::Status colored = eda::LayerService::setLayerColor(board, id, color);
            if (!colored.ok)
                return colored;
        }
        if (found->stackOrder != stackOrder) {
            const eda::Status ordered = eda::LayerService::setLayerStackOrder(board, id, stackOrder);
            if (!ordered.ok)
                return ordered;
        }
        return eda::Status::success();
    });
}

void MainWindow::applyPadEdit(const eda::Pad& pad) {
    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    bool found = false;
    for (auto& candidate : after.pads) {
        if (candidate.id == pad.id) {
            candidate = pad;
            found = true;
            break;
        }
    }
    if (!found) {
        QMessageBox::warning(this, tr("编辑失败"), tr("未找到要修改的焊盘"));
        return;
    }
    applyEdit(before, after, tr("修改焊盘属性"));
}

void MainWindow::applyInstanceEdit(const QString& refdes, double rotationDeg, eda::BoardSide side) {
    if (!m_document.board())
        return;
    eda::Board before = m_document.boardData();
    eda::Board after = before;
    const auto found = std::find_if(after.instances.begin(), after.instances.end(),
                                    [&](const eda::Instance& instance) { return instance.refdes == refdes; });
    if (found == after.instances.end()) {
        QMessageBox::warning(this, tr("编辑失败"), tr("未找到实例 %1").arg(refdes));
        return;
    }
    if (found->rotationDeg == rotationDeg && found->side == side)
        return;
    found->rotationDeg = rotationDeg;
    found->side = side;
    applyBoardEdit(before, after, tr("修改实例属性"));
}

void MainWindow::applyPourEdit(eda::PourId id, const QString& net, double clearance, int priority) {
    if (!m_document.board())
        return;
    eda::Board before = m_document.boardData();
    const auto existing = std::find_if(before.pours.begin(), before.pours.end(),
                                       [&](const eda::CopperPour& pour) { return pour.id == id; });
    if (existing == before.pours.end()) {
        QMessageBox::warning(this, tr("覆铜属性失败"), tr("未找到覆铜 %1").arg(id));
        return;
    }
    if (existing->net == net && existing->clearance == clearance && existing->priority == priority)
        return;
    eda::Board after = before;
    eda::Status status = eda::CopperPourService::setNet(after, id, net);
    if (status.ok)
        status = eda::CopperPourService::setClearance(after, id, clearance);
    if (status.ok)
        status = eda::CopperPourService::setPriority(after, id, priority);
    if (!status.ok) {
        QMessageBox::warning(this, tr("覆铜属性失败"), status.message);
        return;
    }
    applyBoardEdit(before, after, tr("修改覆铜属性"));
}

void MainWindow::deleteSelection() {
    if (m_document.mode() == Document::Mode::Board) {
        deleteBoardSelection();
        return;
    }
    const auto selection = m_document.selection();
    if (selection.isEmpty()) {
        statusBar()->showMessage(tr("没有选中对象"), 2500);
        return;
    }
    QVector<eda::PadId> padIds;
    for (const auto& ref : selection) {
        if (ref.type == ObjectType::Pad)
            padIds.append(ref.padId);
    }
    if (padIds.isEmpty())
        return;

    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    after.pins.erase(std::remove_if(after.pins.begin(), after.pins.end(),
                                    [&](const eda::Pin& pin) { return padIds.contains(pin.padId); }),
                     after.pins.end());
    after.pads.erase(std::remove_if(after.pads.begin(), after.pads.end(),
                                    [&](const eda::Pad& pad) { return padIds.contains(pad.id); }),
                     after.pads.end());
    const auto status =
        m_document.pushCommand(new ReplaceFootprintCommand(&m_document, before, after, tr("删除焊盘及其引脚")));
    if (!status.ok) {
        QMessageBox::warning(this, tr("删除失败"), status.message);
        return;
    }
    m_document.setSelection({});
}

void MainWindow::deleteBoardSelection() {
    const auto selection = m_document.selection();
    if (selection.isEmpty()) {
        statusBar()->showMessage(tr("没有选中对象"), 2500);
        return;
    }
    eda::Board before = m_document.boardData();
    eda::Board after = before;
    QSet<QString> refdes;
    QSet<quint64> trackIds;
    QSet<quint64> viaIds;
    QSet<quint64> pourIds;
    for (const auto& ref : selection) {
        if (ref.type == ObjectType::Instance)
            refdes.insert(ref.refdes);
        else if (ref.type == ObjectType::Track)
            trackIds.insert(ref.objectId);
        else if (ref.type == ObjectType::Via)
            viaIds.insert(ref.objectId);
        else if (ref.type == ObjectType::Pour)
            pourIds.insert(ref.objectId);
    }
    after.instances.erase(std::remove_if(after.instances.begin(), after.instances.end(),
                                         [&](const eda::Instance& item) { return refdes.contains(item.refdes); }),
                          after.instances.end());
    after.tracks.erase(std::remove_if(after.tracks.begin(), after.tracks.end(),
                                      [&](const eda::Track& item) { return trackIds.contains(item.id); }),
                       after.tracks.end());
    after.vias.erase(std::remove_if(after.vias.begin(), after.vias.end(),
                                    [&](const eda::Via& item) { return viaIds.contains(item.id); }),
                     after.vias.end());
    after.pours.erase(std::remove_if(after.pours.begin(), after.pours.end(),
                                     [&](const eda::CopperPour& item) { return pourIds.contains(item.id); }),
                      after.pours.end());
    for (auto& net : after.nets) {
        net.pins.erase(std::remove_if(net.pins.begin(), net.pins.end(),
                                      [&](const eda::PinRef& pin) { return refdes.contains(pin.refdes); }),
                       net.pins.end());
    }
    const auto status =
        m_document.pushCommand(new ReplaceBoardCommand(&m_document, before, after, tr("删除 PCB 对象")));
    if (!status.ok) {
        QMessageBox::warning(this, tr("删除失败"), status.message);
        return;
    }
    m_document.setSelection({});
}

void MainWindow::addPad() {
    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    eda::Pad pad;
    pad.pos = m_document.snap(m_canvas->screenToWorld(m_canvas->canvasViewport().center()));
    pad.shape = eda::PadShape::Circle;
    pad.size = {63, 63};
    pad.drill = 32;
    pad.maskMargin = 4;
    pad.clearance = 10;
    pad.layer = m_document.activeLayer() == eda::kBottomCopper ? eda::kBottomCopper : eda::kTopCopper;
    pad.number = 1;
    for (const auto& existing : after.pads)
        pad.number = qMax(pad.number, existing.number + 1);
    const auto added = after.addPad(pad);
    if (!added.status.ok || !added.value.has_value()) {
        QMessageBox::warning(this, tr("添加失败"), added.status.message);
        return;
    }
    applyEdit(before, after, tr("添加焊盘"));
    m_document.setSelection({ObjectRef{ObjectType::Pad, *added.value, {}, 0}});
}

void MainWindow::addPin() {
    const auto selection = m_document.selection();
    const auto it = std::find_if(selection.begin(), selection.end(),
                                 [](const ObjectRef& ref) { return ref.type == ObjectType::Pad; });
    if (it == selection.end()) {
        statusBar()->showMessage(tr("请先选择一个焊盘"), 3000);
        return;
    }
    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    eda::Pin pin;
    pin.padId = it->padId;
    pin.number = 1;
    if (const auto* pad = after.findPad(pin.padId))
        pin.number = pad->number;
    for (const auto& existing : after.pins)
        pin.number = qMax(pin.number, existing.number + 1);
    pin.name = QString::number(pin.number);
    pin.type = eda::ElectricalType::Passive;
    after.pins.append(pin);
    applyEdit(before, after, tr("添加引脚"));
}

void MainWindow::addHole() {
    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    after.holes.append(eda::MountingHole{m_document.snap(m_canvas->screenToWorld(m_canvas->canvasViewport().center())),
                                         125, false, 50});
    applyEdit(before, after, tr("添加安装孔"));
}

void MainWindow::addSilkArc() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("添加丝印圆弧"));
    auto* layout = new QFormLayout(&dialog);
    auto* cx = dialogLength(&dialog, 0, -100000, 100000);
    auto* cy = dialogLength(&dialog, 0, -100000, 100000);
    auto* radius = dialogLength(&dialog, 50, 0.001, 100000);
    auto* start = dialogAngle(&dialog, 0);
    auto* span = dialogAngle(&dialog, 180);
    auto* width = dialogLength(&dialog, 8, 0.001, 1000);
    layout->addRow(tr("圆心 X"), cx);
    layout->addRow(tr("圆心 Y"), cy);
    layout->addRow(tr("半径"), radius);
    layout->addRow(tr("起始角"), start);
    layout->addRow(tr("扫掠角"), span);
    layout->addRow(tr("线宽"), width);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    auto arc = std::make_unique<eda::SilkArc>();
    const eda::LayerId activeLayer = m_document.activeLayer();
    arc->layer = activeLayer == eda::kBottomCopper || activeLayer == eda::kBottomSilk ||
                         activeLayer == eda::kBottomMask
                     ? eda::kBottomSilk
                     : eda::kTopSilk;
    arc->center = {cx->value(), cy->value()};
    arc->radius = radius->value();
    arc->startAngle = start->value();
    arc->spanAngle = span->value();
    arc->width = width->value();
    after.silk.push_back(std::move(arc));
    applyEdit(before, after, tr("添加丝印圆弧"));
}

void MainWindow::addSilkText(const QPointF& position) {
    bool ok = false;
    const QString text = QInputDialog::getText(this, tr("添加丝印文字"), tr("文字内容"), QLineEdit::Normal,
                                               QStringLiteral("REF**"), &ok);
    if (!ok || text.isEmpty())
        return;
    eda::Footprint before = m_document.footprintData();
    eda::Footprint after = before;
    auto label = std::make_unique<eda::SilkText>();
    const eda::LayerId activeLayer = m_document.activeLayer();
    label->layer = activeLayer == eda::kBottomCopper || activeLayer == eda::kBottomSilk ||
                           activeLayer == eda::kBottomMask
                       ? eda::kBottomSilk
                       : eda::kTopSilk;
    label->pos = m_document.snap(position);
    label->text = text;
    label->height = 50;
    after.silk.push_back(std::move(label));
    applyEdit(before, after, tr("添加丝印文字"));
    setEditorMode(static_cast<int>(CanvasWidget::EditorMode::Select));
    m_selectModeAction->setChecked(true);
}

void MainWindow::setEditorMode(int mode) {
    m_canvas->clearTool();
    m_canvas->setEditorMode(static_cast<CanvasWidget::EditorMode>(mode));
}

void MainWindow::updateTitle() {
    const bool board = m_document.mode() == Document::Mode::Board;
    const QString untitled = board ? tr("未命名 PCB") : tr("未命名封装");
    const QString name = m_document.filePath().isEmpty() ? untitled : QFileInfo(m_document.filePath()).fileName();
    setWindowModified(!m_document.isClean());
    setWindowTitle(tr("%1[*] · EDA-Shiyan %2").arg(name, board ? tr("PCB 编辑器") : tr("封装编辑器")));
    updateDocumentModeActions();
}

void MainWindow::updateSelectionLabel() {
    const int count = m_document.selection().size();
    m_selectionLabel->setText(count == 0 ? tr("未选择") : tr("已选择 %1").arg(count));
}

void MainWindow::selectAnalysisObject(const ObjectRef& ref) {
    if (!m_document.board() || ref.type == ObjectType::None)
        return;
    m_document.setSelection({ref});
    m_canvas->setFocus(Qt::OtherFocusReason);
    statusBar()->showMessage(tr("已在画布中定位分析对象"), 3000);
}

void MainWindow::updateDocumentModeActions() {
    const bool footprintMode = m_document.mode() == Document::Mode::Footprint;
    for (auto* action : m_footprintOnlyActions)
        action->setEnabled(footprintMode);
    for (auto* action : m_boardOnlyActions)
        action->setEnabled(!footprintMode);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
