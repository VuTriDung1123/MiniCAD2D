#pragma once

#include "IO/ProjectManager.h"

#include <QMainWindow>
#include <QString>
#include <memory>

class Dashboard;
class QCloseEvent;
class QStackedWidget;
class Workspace;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void goToWorkspace();
    void openDrawingInWorkspace(const QString& filePath);
    void goToDashboard();

private:
    std::unique_ptr<IO::ProjectManager> m_projectManager;
    QStackedWidget* m_stackedWidget = nullptr;
    Dashboard* m_dashboard = nullptr;
    Workspace* m_workspace = nullptr;
};
