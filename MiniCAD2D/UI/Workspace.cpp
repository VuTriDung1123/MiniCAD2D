#include "UI/Workspace.h"
#include "UI/CadCanvasView.h"

#include <QAction>
#include <QActionGroup>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include <cmath>

Workspace::Workspace(QWidget* parent)
    : QMainWindow(parent)
    , m_document(std::make_unique<Core::Document>())
{
    // Treat embedded QMainWindow as a regular child widget inside MainWindow's QStackedWidget
    setWindowFlags(Qt::Widget);

    setupUI();
    setupDarkTheme();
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
        m_canvasView->rebuildFromDocument();
        m_canvasView->resetView();
    }
    if (m_selectAction != nullptr)
    {
        m_selectAction->setChecked(true);
    }
    if (m_toolStatusLabel != nullptr)
    {
        m_toolStatusLabel->setText("Tool: Select");
    }
    updateCursorCoordinates(QPointF(0.0, 0.0));
}

void Workspace::prepareForHide()
{
    if (m_leftSidebar != nullptr && m_leftSidebar->isFloating())
    {
        m_leftSidebar->setFloating(false);
    }
    if (m_bottomConsole != nullptr && m_bottomConsole->isFloating())
    {
        m_bottomConsole->setFloating(false);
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

void Workspace::setupUI()
{
    // 1. CENTRAL CANVAS (CadCanvasView with Adaptive Grid, Zoom-to-Cursor & Pan)
    m_canvasView = new CadCanvasView(this);
    m_canvasView->setDocument(m_document.get());
    setCentralWidget(m_canvasView);

    connect(m_canvasView, &CadCanvasView::cursorScenePosChanged,
            this, &Workspace::updateCursorCoordinates);
    connect(m_canvasView, &CadCanvasView::zoomChanged,
            this, &Workspace::updateZoomIndicator);

    // 2. LEFT SIDEBAR (Layers & Properties)
    m_leftSidebar = new QDockWidget("Inspector", this);
    m_leftSidebar->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    QTabWidget* tabWidget = new QTabWidget(m_leftSidebar);
    tabWidget->addTab(new QLabel("Danh sach Layer...", tabWidget), "Layers");
    tabWidget->addTab(new QLabel("Thuoc tinh Object...", tabWidget), "Properties");
    m_leftSidebar->setWidget(tabWidget);
    addDockWidget(Qt::LeftDockWidgetArea, m_leftSidebar);

    // 3. BOTTOM COMMAND LINE (Movable + Floatable, non-closable so it can always re-dock)
    m_bottomConsole = new QDockWidget("Command Line", this);
    m_bottomConsole->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    m_bottomConsole->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);

    m_cmdInput = new QLineEdit(m_bottomConsole);
    m_cmdInput->setPlaceholderText("Type a command (e.g. L, R, C, P, M)...");
    m_bottomConsole->setWidget(m_cmdInput);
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

    auto addToolAction = [this](const QString& label) -> QAction* {
        QAction* action = m_topToolBar->addAction(label);
        action->setCheckable(true);
        m_toolActionGroup->addAction(action);
        connect(action, &QAction::triggered, this, [this, label]() {
            if (m_toolStatusLabel != nullptr)
            {
                m_toolStatusLabel->setText("Tool: " + label);
            }
        });
        return action;
    };

    m_selectAction = addToolAction("Select");
    m_selectAction->setChecked(true);
    addToolAction("Line");
    addToolAction("Rectangle");
    addToolAction("Circle");
    addToolAction("Polygon");
    m_topToolBar->addSeparator();
    addToolAction("Move");
    addToolAction("Rotate");
    addToolAction("Scale");

    // View controls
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
        QLineEdit { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 8px; font-family: Consolas; }
        QTabWidget::pane { border: 1px solid #3B4B5C; background: #2D3A48; }
        QTabBar::tab { background: #222C37; color: #8C99A6; padding: 8px 12px; }
        QTabBar::tab:selected { background: #2D3A48; color: #FFFFFF; }
        QLabel { color: #D3D8DE; padding: 4px 8px; }
        QStatusBar { background-color: #192028; color: #D3D8DE; border-top: 1px solid #2D3A48; }
    )";
    setStyleSheet(style);
}
