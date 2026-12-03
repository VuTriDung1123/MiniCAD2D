#include "UI/Workspace.h"

#include <QAction>
#include <QActionGroup>
#include <QDockWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>

Workspace::Workspace(QWidget* parent)
    : QMainWindow(parent)
{
    // Treat embedded QMainWindow as a regular child widget inside MainWindow's QStackedWidget
    setWindowFlags(Qt::Widget);

    setupUI();
    setupDarkTheme();
}

Workspace::~Workspace() = default;

void Workspace::newDrawing()
{
    if (m_scene != nullptr)
    {
        m_scene->clear();
    }
    if (m_selectAction != nullptr)
    {
        m_selectAction->setChecked(true);
    }
    if (m_toolStatusLabel != nullptr)
    {
        m_toolStatusLabel->setText("Tool: Select");
    }
    if (m_coordStatusLabel != nullptr)
    {
        m_coordStatusLabel->setText("X: 0.00  Y: 0.00");
    }
    if (m_zoomStatusLabel != nullptr)
    {
        m_zoomStatusLabel->setText("Zoom: 100%");
    }
}

void Workspace::prepareForHide()
{
    // Prevent floating dock widgets from lingering when navigating back to Dashboard
    if (m_leftSidebar != nullptr && m_leftSidebar->isFloating())
    {
        m_leftSidebar->setFloating(false);
    }
    if (m_bottomConsole != nullptr && m_bottomConsole->isFloating())
    {
        m_bottomConsole->setFloating(false);
    }
}

void Workspace::setupUI()
{
    // 1. CENTRAL CANVAS
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-5000, -5000, 10000, 10000);

    m_view = new QGraphicsView(m_scene, this);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setRenderHint(QPainter::Antialiasing);
    setCentralWidget(m_view);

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

    // Panel visibility toggle so closing the left dock never makes it unrecoverable
    m_topToolBar->addSeparator();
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
