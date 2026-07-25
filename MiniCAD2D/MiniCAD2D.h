#pragma once
#include <QtWidgets/QMainWindow>
#include <QGraphicsScene>

// Forward declaration để build nhanh hơn
class QGraphicsView;
class QToolBar;
class QDockWidget;
class QTabWidget;
class QLineEdit;

class MiniCAD2D : public QMainWindow
{
    Q_OBJECT

public:
    MiniCAD2D(QWidget* parent = nullptr);
    ~MiniCAD2D();

private:
    // XÓA DÒNG NÀY: Ui::MiniCAD2DClass ui;

    // Khai báo các component chính của giao diện
    QGraphicsScene* m_scene;
    QGraphicsView* m_view;

    QToolBar* m_topToolBar;
    QDockWidget* m_leftSidebar;
    QDockWidget* m_bottomConsole;

    void setupUI();
    void setupDarkTheme();
};