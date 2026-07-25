#include "MiniCAD2D.h"
#include <QGraphicsView>
#include <QToolBar>
#include <QDockWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QAction>

MiniCAD2D::MiniCAD2D(QWidget* parent)
    : QMainWindow(parent)
{
    // Gọi hàm dựng giao diện thay vì setupUi(this)
    setupUI();
    setupDarkTheme();

    // Kích thước mặc định khi mở app
    resize(1280, 720);
    setWindowTitle("Mini CAD 2D");
}

MiniCAD2D::~MiniCAD2D()
{
}

void MiniCAD2D::setupUI()
{
    // ---------------------------------------------------
    // 1. CANVAS CHÍNH (Central Widget)
    // ---------------------------------------------------
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-5000, -5000, 10000, 10000);

    m_view = new QGraphicsView(m_scene, this);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setRenderHint(QPainter::Antialiasing);

    // Biến View thành vùng trung tâm của cửa sổ
    setCentralWidget(m_view);

    // ---------------------------------------------------
    // 2. THANH CÔNG CỤ TRÊN CÙNG (Top Ribbon/Toolbar)
    // ---------------------------------------------------
    m_topToolBar = new QToolBar("Draw Tools", this);
    m_topToolBar->setMovable(false); // Khóa Toolbar lại cho giống AutoCAD
    addToolBar(Qt::TopToolBarArea, m_topToolBar);

    // Thêm vài nút bấm cơ bản bằng QAction
    m_topToolBar->addAction("Line");
    m_topToolBar->addAction("Rectangle");
    m_topToolBar->addAction("Circle");
    m_topToolBar->addSeparator();
    m_topToolBar->addAction("Move");

    // ---------------------------------------------------
    // 3. THANH SIDEBAR BÊN TRÁI (Layers & Properties)
    // ---------------------------------------------------
    m_leftSidebar = new QDockWidget("Workspace", this);
    m_leftSidebar->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    // Tạo 1 TabWidget để chứa nội dung của Sidebar
    QTabWidget* tabWidget = new QTabWidget(m_leftSidebar);
    tabWidget->addTab(new QLabel(" Danh sách Layer sẽ ở đây..."), "Layers");
    tabWidget->addTab(new QLabel(" Thuộc tính Object sẽ ở đây..."), "Properties");

    m_leftSidebar->setWidget(tabWidget);

    // Gắn Sidebar vào lề trái của Main Window
    addDockWidget(Qt::LeftDockWidgetArea, m_leftSidebar);

    // ---------------------------------------------------
    // 4. THANH COMMAND LINE BÊN DƯỚI
    // ---------------------------------------------------
    m_bottomConsole = new QDockWidget("Command Line", this);
    m_bottomConsole->setFeatures(QDockWidget::DockWidgetFloatable); // Cho phép làm nổi, không cho đóng

    QLineEdit* cmdInput = new QLineEdit(m_bottomConsole);
    cmdInput->setPlaceholderText("Type a command...");
    m_bottomConsole->setWidget(cmdInput);

    // Gắn Command Line vào lề dưới
    addDockWidget(Qt::BottomDockWidgetArea, m_bottomConsole);
}

void MiniCAD2D::setupDarkTheme()
{
    // Giữ nguyên đoạn mã QSS (Qt Style Sheets) ở bước trước
    // Cập nhật thêm màu cho QTabWidget để đồng bộ
    QString style = R"(
        QMainWindow { background-color: #222C37; }
        QGraphicsView { background-color: #1E2832; border: none; }
        
        QDockWidget { color: #FFFFFF; font-weight: bold; }
        QDockWidget::title { background: #2D3A48; padding: 5px; }
        
        QToolBar { background-color: #2D3A48; border-bottom: 1px solid #1E2832; spacing: 8px; padding: 4px; }
        QToolBar QToolButton { color: #D3D8DE; padding: 6px; border-radius: 4px; }
        QToolBar QToolButton:hover { background-color: #3B4B5C; }
        QToolBar QToolButton:pressed { background-color: #FFB6C1; color: #1E2832; }

        QLineEdit { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 8px; font-family: Consolas; }
        
        QTabWidget::pane { border: 1px solid #3B4B5C; background: #2D3A48; }
        QTabBar::tab { background: #222C37; color: #8C99A6; padding: 8px 12px; border: 1px solid #222C37; }
        QTabBar::tab:selected { background: #2D3A48; color: #FFFFFF; border-bottom-color: #2D3A48; }
        QLabel { color: #D3D8DE; padding: 10px; }
    )";

    this->setStyleSheet(style);
}