#include "UI/MainWindow.h"
#include "UI/Dashboard.h"
#include "UI/Workspace.h"

#include <QCloseEvent>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_projectManager(std::make_unique<IO::ProjectManager>())
{
    resize(1280, 720);
    setWindowTitle("Mini CAD 2D");

    m_stackedWidget = new QStackedWidget(this);
    setCentralWidget(m_stackedWidget);

    m_dashboard = new Dashboard(m_projectManager.get(), m_stackedWidget);
    m_workspace = new Workspace(m_projectManager.get(), m_stackedWidget);

    m_stackedWidget->addWidget(m_dashboard);
    m_stackedWidget->addWidget(m_workspace);

    connect(m_dashboard, &Dashboard::requestNewDrawing, this, &MainWindow::goToWorkspace);
    connect(m_dashboard, &Dashboard::requestOpenDrawing, this, &MainWindow::openDrawingInWorkspace);
    connect(m_dashboard, &Dashboard::requestToggleTheme, this, &MainWindow::toggleTheme);
    connect(m_workspace, &Workspace::requestBackToDashboard, this, &MainWindow::goToDashboard);
    connect(m_workspace, &Workspace::documentTitleChanged, this, &QWidget::setWindowTitle);
    connect(m_workspace, &Workspace::requestToggleTheme, this, &MainWindow::toggleTheme);

    m_stackedWidget->setCurrentIndex(0);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_stackedWidget->currentIndex() == 1 && m_workspace != nullptr)
    {
        if (!m_workspace->confirmDiscardIfDirty())
        {
            event->ignore();
            return;
        }
    }
    event->accept();
}

void MainWindow::goToWorkspace()
{
    m_workspace->newDrawing();
    m_stackedWidget->setCurrentIndex(1);
}

void MainWindow::openDrawingInWorkspace(const QString& filePath)
{
    if (m_workspace->openDrawing(filePath))
    {
        m_stackedWidget->setCurrentIndex(1);
    }
}

void MainWindow::goToDashboard()
{
    m_workspace->prepareForHide();
    m_dashboard->refreshFileList();
    setWindowTitle("Mini CAD 2D");
    m_stackedWidget->setCurrentIndex(0);
}

void MainWindow::toggleTheme()
{
    m_currentTheme = (m_currentTheme == AppTheme::Dark) ? AppTheme::Sakura : AppTheme::Dark;
    m_dashboard->applyTheme(m_currentTheme);
    m_workspace->applyTheme(m_currentTheme);
}
