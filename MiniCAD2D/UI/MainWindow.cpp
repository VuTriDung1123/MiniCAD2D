#include "UI/MainWindow.h"
#include "UI/Dashboard.h"
#include "UI/Workspace.h"

#include <QStackedWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    resize(1280, 720);
    setWindowTitle("Mini CAD 2D");

    m_stackedWidget = new QStackedWidget(this);
    setCentralWidget(m_stackedWidget);

    m_dashboard = new Dashboard(m_stackedWidget);
    m_workspace = new Workspace(m_stackedWidget);

    // Index 0: Dashboard, Index 1: Workspace
    m_stackedWidget->addWidget(m_dashboard);
    m_stackedWidget->addWidget(m_workspace);

    connect(m_dashboard, &Dashboard::requestNewDrawing, this, &MainWindow::goToWorkspace);
    connect(m_workspace, &Workspace::requestBackToDashboard, this, &MainWindow::goToDashboard);

    m_stackedWidget->setCurrentIndex(0);
}

void MainWindow::goToWorkspace()
{
    m_workspace->newDrawing();
    m_stackedWidget->setCurrentIndex(1);
}

void MainWindow::goToDashboard()
{
    m_workspace->prepareForHide();
    m_stackedWidget->setCurrentIndex(0);
}
