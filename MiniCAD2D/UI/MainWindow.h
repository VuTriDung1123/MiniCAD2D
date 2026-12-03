#pragma once

#include <QMainWindow>

class QStackedWidget;
class Dashboard;
class Workspace;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QStackedWidget* m_stackedWidget = nullptr;
    Dashboard* m_dashboard = nullptr;
    Workspace* m_workspace = nullptr;

private slots:
    void goToWorkspace();
    void goToDashboard();
};
