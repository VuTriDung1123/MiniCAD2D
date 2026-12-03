#pragma once

#include <QMainWindow>

class QAction;
class QActionGroup;
class QDockWidget;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QTabWidget;
class QToolBar;

class Workspace : public QMainWindow
{
    Q_OBJECT

public:
    explicit Workspace(QWidget* parent = nullptr);
    ~Workspace() override;

    void newDrawing();
    void prepareForHide();

signals:
    void requestBackToDashboard();

private:
    void setupUI();
    void setupDarkTheme();

    QGraphicsScene* m_scene = nullptr;
    QGraphicsView* m_view = nullptr;

    QToolBar* m_topToolBar = nullptr;
    QActionGroup* m_toolActionGroup = nullptr;
    QAction* m_selectAction = nullptr;

    QDockWidget* m_leftSidebar = nullptr;
    QDockWidget* m_bottomConsole = nullptr;
    QLineEdit* m_cmdInput = nullptr;

    QLabel* m_toolStatusLabel = nullptr;
    QLabel* m_coordStatusLabel = nullptr;
    QLabel* m_zoomStatusLabel = nullptr;
};
