#include "UI/Workspace.h"
#include "Core/Circle.h"
#include "Core/Line.h"
#include "Core/Matrix3x3.h"
#include "Core/Rectangle.h"
#include "UI/CadCanvasView.h"
#include "UI/LayersPanel.h"
#include "UI/PropertiesPanel.h"
#include "UI/States/DrawCircleState.h"
#include "UI/States/DrawLineState.h"
#include "UI/States/DrawPolygonState.h"
#include "UI/States/DrawRectState.h"
#include "UI/States/SelectState.h"
#include "UI/States/TransformState.h"

#include <QAction>
#include <QActionGroup>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>
#include <cmath>

namespace
{

bool parseDoubleArg(const QString& token, double& outValue)
{
    bool ok = false;
    const double val = token.toDouble(&ok);
    if (!ok || !std::isfinite(val))
    {
        return false;
    }
    outValue = val;
    return true;
}

} // namespace

Workspace::Workspace(QWidget* parent)
    : QMainWindow(parent)
    , m_document(std::make_unique<Core::Document>())
{
    setWindowFlags(Qt::Widget);

    setupUI();
    setupDarkTheme();
    syncInspectorPanels();
    setToolMode(ToolMode::Select);
}

Workspace::~Workspace() = default;

void Workspace::newDrawing()
{
    if (m_document != nullptr)
    {
        m_document->clear();
    }
    if (m_canvasView != nullptr)
    {
        m_canvasView->cancelCurrentState();
        m_canvasView->rebuildFromDocument();
        m_canvasView->resetView();
    }
    if (m_cmdLog != nullptr)
    {
        m_cmdLog->clear();
        appendConsoleLog("New drawing initialized. Type HELP for available commands.");
    }
    syncInspectorPanels();
    setToolMode(ToolMode::Select);
    updateCursorCoordinates(QPointF(0.0, 0.0));
}

void Workspace::prepareForHide()
{
    if (m_canvasView != nullptr)
    {
        m_canvasView->cancelCurrentState();
    }
    if (m_leftSidebar != nullptr && m_leftSidebar->isFloating())
    {
        m_leftSidebar->setFloating(false);
    }
    if (m_bottomConsole != nullptr && m_bottomConsole->isFloating())
    {
        m_bottomConsole->setFloating(false);
    }
}

void Workspace::setToolMode(ToolMode mode)
{
    if (m_toolActions.contains(mode) && m_toolActions[mode] != nullptr)
    {
        m_toolActions[mode]->setChecked(true);
    }
    if (m_toolStatusLabel != nullptr)
    {
        m_toolStatusLabel->setText("Tool: " + toolModeToString(mode));
    }

    if (m_canvasView == nullptr)
    {
        return;
    }

    switch (mode)
    {
    case ToolMode::Line:
        m_canvasView->setState(std::make_unique<DrawLineState>());
        break;
    case ToolMode::Rectangle:
        m_canvasView->setState(std::make_unique<DrawRectState>());
        break;
    case ToolMode::Circle:
        m_canvasView->setState(std::make_unique<DrawCircleState>());
        break;
    case ToolMode::Polygon:
        m_canvasView->setState(std::make_unique<DrawPolygonState>());
        break;
    case ToolMode::Move:
    case ToolMode::Rotate:
    case ToolMode::Scale:
        m_canvasView->setState(std::make_unique<TransformState>(mode));
        break;
    case ToolMode::Select:
        m_canvasView->setState(std::make_unique<SelectState>());
        break;
    }
}

void Workspace::executeCommand(const QString& rawCommand)
{
    const QString trimmed = rawCommand.trimmed();
    if (trimmed.isEmpty())
    {
        return;
    }

    appendConsoleLog("> " + trimmed);

    const QStringList tokens = trimmed.split(QRegularExpression("[\\s,]+"), Qt::SkipEmptyParts);
    if (tokens.isEmpty())
    {
        return;
    }

    const QString cmd = tokens[0].toUpper();

    // Strict allowlist CAD command parser (never delegates to OS shell)
    if (cmd == "S" || cmd == "SELECT" || cmd == "ESC" || cmd == "CANCEL")
    {
        setToolMode(ToolMode::Select);
        return;
    }

    if (cmd == "L" || cmd == "LINE")
    {
        if (tokens.size() == 5)
        {
            double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
            if (parseDoubleArg(tokens[1], x1) && parseDoubleArg(tokens[2], y1) &&
                parseDoubleArg(tokens[3], x2) && parseDoubleArg(tokens[4], y2))
            {
                auto line = std::make_shared<Core::Line>(QPointF(x1, y1), QPointF(x2, y2));
                line->setStyle(m_canvasView->activeStyle());
                m_canvasView->commitNewShape(line);
                return;
            }
            appendConsoleLog("Usage: LINE x1 y1 x2 y2");
            return;
        }
        setToolMode(ToolMode::Line);
        return;
    }

    if (cmd == "R" || cmd == "RECT" || cmd == "RECTANGLE")
    {
        if (tokens.size() == 5)
        {
            double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
            if (parseDoubleArg(tokens[1], x1) && parseDoubleArg(tokens[2], y1) &&
                parseDoubleArg(tokens[3], x2) && parseDoubleArg(tokens[4], y2))
            {
                auto rect = std::make_shared<Core::Rectangle>(QPointF(x1, y1), QPointF(x2, y2));
                rect->setStyle(m_canvasView->activeStyle());
                m_canvasView->commitNewShape(rect);
                return;
            }
            appendConsoleLog("Usage: RECT x1 y1 x2 y2");
            return;
        }
        setToolMode(ToolMode::Rectangle);
        return;
    }

    if (cmd == "C" || cmd == "CIRCLE")
    {
        if (tokens.size() == 4)
        {
            double cx = 0.0, cy = 0.0, r = 0.0;
            if (parseDoubleArg(tokens[1], cx) && parseDoubleArg(tokens[2], cy) &&
                parseDoubleArg(tokens[3], r) && r > 0.0)
            {
                auto circle = std::make_shared<Core::Circle>(QPointF(cx, cy), r);
                circle->setStyle(m_canvasView->activeStyle());
                m_canvasView->commitNewShape(circle);
                return;
            }
            appendConsoleLog("Usage: CIRCLE cx cy radius (radius > 0)");
            return;
        }
        setToolMode(ToolMode::Circle);
        return;
    }

    if (cmd == "P" || cmd == "POLY" || cmd == "POLYGON")
    {
        setToolMode(ToolMode::Polygon);
        return;
    }

    if (cmd == "M" || cmd == "MOVE")
    {
        if (tokens.size() == 3)
        {
            double dx = 0.0, dy = 0.0;
            if (parseDoubleArg(tokens[1], dx) && parseDoubleArg(tokens[2], dy))
            {
                if (!m_canvasView->applyTransformToSelection(Core::Matrix3x3::translation(dx, dy)))
                {
                    appendConsoleLog("No unlocked shapes selected to move.");
                }
                else
                {
                    appendConsoleLog(QString("Moved selection by (%1, %2).").arg(dx).arg(dy));
                }
                return;
            }
            appendConsoleLog("Usage: MOVE dx dy");
            return;
        }
        setToolMode(ToolMode::Move);
        return;
    }

    if (cmd == "RO" || cmd == "ROTATE")
    {
        if (tokens.size() == 2)
        {
            double angle = 0.0;
            if (parseDoubleArg(tokens[1], angle))
            {
                if (!m_canvasView->hasSelection())
                {
                    appendConsoleLog("No shapes selected to rotate.");
                    return;
                }
                const QPointF pivot = m_canvasView->selectionBoundingRect().center();
                if (m_canvasView->applyTransformToSelection(Core::Matrix3x3::rotationAround(pivot, angle)))
                {
                    appendConsoleLog(QString("Rotated selection by %1 deg.").arg(angle));
                }
                return;
            }
            appendConsoleLog("Usage: ROTATE angleDegrees");
            return;
        }
        setToolMode(ToolMode::Rotate);
        return;
    }

    if (cmd == "SC" || cmd == "SCALE")
    {
        if (tokens.size() == 2 || tokens.size() == 3)
        {
            double sx = 1.0, sy = 1.0;
            const bool okX = parseDoubleArg(tokens[1], sx);
            const bool okY = (tokens.size() == 3) ? parseDoubleArg(tokens[2], sy) : (sy = sx, true);
            if (okX && okY && std::abs(sx) >= 0.05 && std::abs(sy) >= 0.05)
            {
                if (!m_canvasView->hasSelection())
                {
                    appendConsoleLog("No shapes selected to scale.");
                    return;
                }
                const QPointF pivot = m_canvasView->selectionBoundingRect().center();
                if (m_canvasView->applyTransformToSelection(Core::Matrix3x3::scalingAround(pivot, sx, sy)))
                {
                    appendConsoleLog(QString("Scaled selection by (%1, %2).").arg(sx).arg(sy));
                }
                return;
            }
            appendConsoleLog("Usage: SCALE sx [sy] (|s| >= 0.05)");
            return;
        }
        setToolMode(ToolMode::Scale);
        return;
    }

    if (cmd == "DEL" || cmd == "DELETE")
    {
        if (m_canvasView->deleteSelectedShapes() == 0)
        {
            appendConsoleLog("No unlocked shapes selected to delete.");
        }
        return;
    }

    if (cmd == "Z" || cmd == "ZOOM" || cmd == "RESET")
    {
        if (m_canvasView != nullptr)
        {
            m_canvasView->resetView();
            appendConsoleLog("Viewport reset to (0, 0) at 100%.");
        }
        return;
    }

    if (cmd == "CLEAR" || cmd == "CLS")
    {
        if (m_cmdLog != nullptr)
        {
            m_cmdLog->clear();
        }
        return;
    }

    if (cmd == "HELP" || cmd == "?")
    {
        appendConsoleLog(
            "Commands: S/SELECT | L/LINE [x1 y1 x2 y2] | R/RECT [x1 y1 x2 y2] | "
            "C/CIRCLE [cx cy r] | P/POLYGON | M/MOVE [dx dy] | RO/ROTATE [deg] | "
            "SC/SCALE [sx [sy]] | DEL/DELETE | Z/RESET | CLEAR");
        return;
    }

    appendConsoleLog(QString("Unknown command '%1'. Type HELP for available commands.").arg(cmd));
}

void Workspace::appendConsoleLog(const QString& message)
{
    if (m_cmdLog != nullptr && !message.isEmpty())
    {
        m_cmdLog->appendPlainText(message);
    }
}

void Workspace::updateCursorCoordinates(const QPointF& scenePos)
{
    if (m_coordStatusLabel != nullptr)
    {
        m_coordStatusLabel->setText(
            QString("X: %1  Y: %2")
                .arg(scenePos.x(), 0, 'f', 2)
                .arg(scenePos.y(), 0, 'f', 2));
    }
}

void Workspace::updateZoomIndicator(double zoomFactor)
{
    if (m_zoomStatusLabel != nullptr)
    {
        const int percent = static_cast<int>(std::lround(zoomFactor * 100.0));
        m_zoomStatusLabel->setText(QString("Zoom: %1%").arg(percent));
    }
}

void Workspace::onCommandEntered()
{
    if (m_cmdInput == nullptr)
    {
        return;
    }
    const QString text = m_cmdInput->text();
    m_cmdInput->clear();
    executeCommand(text);
}

void Workspace::syncInspectorPanels()
{
    if (m_layersPanel != nullptr)
    {
        m_layersPanel->refresh();
    }
    if (m_propertiesPanel != nullptr && m_canvasView != nullptr && m_document != nullptr)
    {
        m_propertiesPanel->refreshLayers(m_document.get());
        m_propertiesPanel->syncFromSelection(
            m_canvasView->selectedShapes(),
            m_canvasView->activeStyle(),
            m_document->activeLayerName());
    }
}

void Workspace::setupUI()
{
    // 1. CENTRAL CANVAS
    m_canvasView = new CadCanvasView(this);
    m_canvasView->setDocument(m_document.get());
    setCentralWidget(m_canvasView);

    connect(m_canvasView, &CadCanvasView::cursorScenePosChanged,
            this, &Workspace::updateCursorCoordinates);
    connect(m_canvasView, &CadCanvasView::zoomChanged,
            this, &Workspace::updateZoomIndicator);
    connect(m_canvasView, &CadCanvasView::statusMessage,
            this, &Workspace::appendConsoleLog);
    connect(m_canvasView, &CadCanvasView::requestToolMode,
            this, &Workspace::setToolMode);
    connect(m_canvasView, &CadCanvasView::selectionChanged,
            this, &Workspace::syncInspectorPanels);

    // 2. LEFT SIDEBAR (LayersPanel + PropertiesPanel)
    m_leftSidebar = new QDockWidget("Inspector", this);
    m_leftSidebar->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_leftSidebar->setMinimumWidth(240);

    QTabWidget* tabWidget = new QTabWidget(m_leftSidebar);
    m_layersPanel = new LayersPanel(tabWidget);
    m_layersPanel->setDocument(m_document.get());

    m_propertiesPanel = new PropertiesPanel(tabWidget);
    m_propertiesPanel->refreshLayers(m_document.get());

    tabWidget->addTab(m_propertiesPanel, "Properties");
    tabWidget->addTab(m_layersPanel, "Layers");
    m_leftSidebar->setWidget(tabWidget);
    addDockWidget(Qt::LeftDockWidgetArea, m_leftSidebar);

    connect(m_layersPanel, &LayersPanel::layersChanged, this, [this]() {
        m_canvasView->refreshLayerVisibility();
        m_propertiesPanel->refreshLayers(m_document.get());
    });
    connect(m_layersPanel, &LayersPanel::activeLayerChanged, this, [this](const QString& layerName) {
        appendConsoleLog(QString("Active layer set to '%1'.").arg(layerName));
        syncInspectorPanels();
    });

    connect(m_propertiesPanel, &PropertiesPanel::styleChanged,
            m_canvasView, &CadCanvasView::applyStyleToSelection);
    connect(m_propertiesPanel, &PropertiesPanel::layerAssignmentRequested,
            m_canvasView, &CadCanvasView::moveSelectionToLayer);
    connect(m_propertiesPanel, &PropertiesPanel::moveRequested, this, [this](double dx, double dy) {
        if (m_canvasView->applyTransformToSelection(Core::Matrix3x3::translation(dx, dy)))
        {
            appendConsoleLog(QString("Moved selection by (%1, %2).").arg(dx).arg(dy));
        }
    });
    connect(m_propertiesPanel, &PropertiesPanel::rotateRequested, this, [this](double angleDeg) {
        if (m_canvasView->hasSelection())
        {
            const QPointF pivot = m_canvasView->selectionBoundingRect().center();
            if (m_canvasView->applyTransformToSelection(Core::Matrix3x3::rotationAround(pivot, angleDeg)))
            {
                appendConsoleLog(QString("Rotated selection by %1 deg.").arg(angleDeg));
            }
        }
    });
    connect(m_propertiesPanel, &PropertiesPanel::scaleRequested, this, [this](double sx, double sy) {
        if (m_canvasView->hasSelection())
        {
            const QPointF pivot = m_canvasView->selectionBoundingRect().center();
            if (m_canvasView->applyTransformToSelection(Core::Matrix3x3::scalingAround(pivot, sx, sy)))
            {
                appendConsoleLog(QString("Scaled selection by (%1, %2).").arg(sx).arg(sy));
            }
        }
    });

    // 3. BOTTOM COMMAND LINE (History Log + Input)
    m_bottomConsole = new QDockWidget("Command Line", this);
    m_bottomConsole->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    m_bottomConsole->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);

    QWidget* consoleContainer = new QWidget(m_bottomConsole);
    QVBoxLayout* consoleLayout = new QVBoxLayout(consoleContainer);
    consoleLayout->setContentsMargins(4, 4, 4, 4);
    consoleLayout->setSpacing(4);

    m_cmdLog = new QPlainTextEdit(consoleContainer);
    m_cmdLog->setReadOnly(true);
    m_cmdLog->setMaximumBlockCount(300);
    m_cmdLog->setFixedHeight(76);
    m_cmdLog->setPlaceholderText("Command history...");

    m_cmdInput = new QLineEdit(consoleContainer);
    m_cmdInput->setPlaceholderText("Type a command (e.g. L, R, C, P, MOVE 10 20, ROTATE 45, SCALE 1.5, HELP)...");
    connect(m_cmdInput, &QLineEdit::returnPressed, this, &Workspace::onCommandEntered);

    consoleLayout->addWidget(m_cmdLog);
    consoleLayout->addWidget(m_cmdInput);
    m_bottomConsole->setWidget(consoleContainer);
    addDockWidget(Qt::BottomDockWidgetArea, m_bottomConsole);

    // 4. TOP TOOLBAR
    m_topToolBar = new QToolBar("Draw Tools", this);
    m_topToolBar->setMovable(false);
    addToolBar(Qt::TopToolBarArea, m_topToolBar);

    QAction* backAction = m_topToolBar->addAction("Dashboard");
    connect(backAction, &QAction::triggered, this, &Workspace::requestBackToDashboard);
    m_topToolBar->addSeparator();

    m_toolActionGroup = new QActionGroup(this);
    m_toolActionGroup->setExclusive(true);

    auto addToolAction = [this](ToolMode mode, const QString& label) -> QAction* {
        QAction* action = m_topToolBar->addAction(label);
        action->setCheckable(true);
        m_toolActionGroup->addAction(action);
        m_toolActions.insert(mode, action);
        connect(action, &QAction::triggered, this, [this, mode]() {
            setToolMode(mode);
        });
        return action;
    };

    addToolAction(ToolMode::Select, "Select");
    addToolAction(ToolMode::Line, "Line");
    addToolAction(ToolMode::Rectangle, "Rectangle");
    addToolAction(ToolMode::Circle, "Circle");
    addToolAction(ToolMode::Polygon, "Polygon");
    m_topToolBar->addSeparator();
    addToolAction(ToolMode::Move, "Move");
    addToolAction(ToolMode::Rotate, "Rotate");
    addToolAction(ToolMode::Scale, "Scale");

    QAction* deleteAction = m_topToolBar->addAction("Delete");
    connect(deleteAction, &QAction::triggered, m_canvasView, &CadCanvasView::deleteSelectedShapes);

    m_topToolBar->addSeparator();
    QAction* resetViewAction = m_topToolBar->addAction("Reset View");
    connect(resetViewAction, &QAction::triggered, m_canvasView, &CadCanvasView::resetView);

    QAction* toggleInspectorAction = m_leftSidebar->toggleViewAction();
    toggleInspectorAction->setText("Inspector");
    m_topToolBar->addAction(toggleInspectorAction);

    // 5. STATUS BAR
    m_toolStatusLabel = new QLabel("Tool: Select", this);
    m_coordStatusLabel = new QLabel("X: 0.00  Y: 0.00", this);
    m_zoomStatusLabel = new QLabel("Zoom: 100%", this);

    statusBar()->addWidget(m_toolStatusLabel, 1);
    statusBar()->addPermanentWidget(m_coordStatusLabel);
    statusBar()->addPermanentWidget(m_zoomStatusLabel);
}

void Workspace::setupDarkTheme()
{
    const QString style = R"(
        QMainWindow { background-color: #222C37; }
        QGraphicsView { background-color: #1E2832; border: none; }
        QDockWidget { color: #FFFFFF; font-weight: bold; }
        QDockWidget::title { background: #2D3A48; padding: 5px; }
        QToolBar { background-color: #2D3A48; border-bottom: 1px solid #1E2832; spacing: 6px; padding: 4px; }
        QToolBar QToolButton { color: #D3D8DE; padding: 6px 10px; border-radius: 4px; }
        QToolBar QToolButton:hover { background-color: #3B4B5C; }
        QToolBar QToolButton:pressed { background-color: #4A5D72; color: #FFFFFF; }
        QToolBar QToolButton:checked { background-color: #3B7DDD; color: #FFFFFF; }
        QPlainTextEdit { background-color: #192028; color: #A9B7C6; border: 1px solid #3B4B5C; font-family: Consolas; font-size: 12px; }
        QLineEdit { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 6px 8px; font-family: Consolas; }
        QTabWidget::pane { border: 1px solid #3B4B5C; background: #2D3A48; }
        QTabBar::tab { background: #222C37; color: #8C99A6; padding: 8px 12px; }
        QTabBar::tab:selected { background: #2D3A48; color: #FFFFFF; }
        QGroupBox { color: #D3D8DE; border: 1px solid #3B4B5C; border-radius: 4px; margin-top: 8px; padding-top: 6px; }
        QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }
        QPushButton { background-color: #3B4B5C; color: #FFFFFF; border: 1px solid #5C6A79; padding: 5px 8px; border-radius: 3px; }
        QPushButton:hover { background-color: #4A5D72; }
        QPushButton:disabled { background-color: #26313D; color: #6E7B88; border-color: #354352; }
        QDoubleSpinBox, QComboBox { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 3px 6px; border-radius: 3px; }
        QTableWidget { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; selection-background-color: #3B7DDD; }
        QHeaderView::section { background-color: #222C37; color: #D3D8DE; padding: 4px; border: none; }
        QLabel { color: #D3D8DE; padding: 2px 4px; }
        QStatusBar { background-color: #192028; color: #D3D8DE; border-top: 1px solid #2D3A48; }
    )";
    setStyleSheet(style);
}
