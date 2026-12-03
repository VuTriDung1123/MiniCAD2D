#include "UI/Dashboard.h"

#include <QAbstractItemView>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace
{

constexpr int kRoleFullPath = Qt::UserRole + 1;
constexpr int kRoleIsDir = Qt::UserRole + 2;

QString formatFileSize(qint64 bytes)
{
    if (bytes < 1024)
    {
        return QString("%1 B").arg(bytes);
    }
    if (bytes < 1024 * 1024)
    {
        return QString("%1 KB").arg(static_cast<double>(bytes) / 1024.0, 0, 'f', 1);
    }
    return QString("%1 MB").arg(static_cast<double>(bytes) / (1024.0 * 1024.0), 0, 'f', 2);
}

} // namespace

Dashboard::Dashboard(IO::ProjectManager* projectManager, QWidget* parent)
    : QWidget(parent)
    , m_projectManager(projectManager)
{
    if (m_projectManager != nullptr)
    {
        m_projectManager->ensureWorkspaceExists();
        m_currentDir = m_projectManager->workspaceRoot();
    }

    setupUI();
    setupDarkTheme();
    updateNavigationStyles();
    refreshFileList();
}

void Dashboard::setupUI()
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ==========================================
    // LEFT COLUMN: SIDEBAR
    // ==========================================
    QWidget* sidebar = new QWidget(this);
    sidebar->setFixedWidth(250);
    sidebar->setObjectName("Sidebar");

    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(20, 20, 20, 20);
    sidebarLayout->setSpacing(12);

    QLabel* logoLabel = new QLabel("MiniCAD", sidebar);
    logoLabel->setObjectName("Logo");
    sidebarLayout->addWidget(logoLabel);
    sidebarLayout->addSpacing(16);

    m_btnNewDrawing = new QPushButton("New Drawing", sidebar);
    m_btnUpload = new QPushButton("Open / Import...", sidebar);
    m_btnNewFolder = new QPushButton("New Folder", sidebar);

    sidebarLayout->addWidget(m_btnNewDrawing);
    sidebarLayout->addWidget(m_btnUpload);
    sidebarLayout->addWidget(m_btnNewFolder);
    sidebarLayout->addSpacing(16);

    m_btnRecentNav = new QPushButton("Recent", sidebar);
    m_btnLocalNav = new QPushButton("MiniCAD Local", sidebar);
    m_btnRecentNav->setObjectName("NavButton");
    m_btnLocalNav->setObjectName("NavButton");
    m_btnRecentNav->setCheckable(true);
    m_btnLocalNav->setCheckable(true);

    sidebarLayout->addWidget(m_btnRecentNav);
    sidebarLayout->addWidget(m_btnLocalNav);

    sidebarLayout->addStretch();
    sidebarLayout->addWidget(new QLabel("Mini CAD 2D v1.0", sidebar));

    mainLayout->addWidget(sidebar);

    connect(m_btnNewDrawing, &QPushButton::clicked, this, &Dashboard::requestNewDrawing);
    connect(m_btnUpload, &QPushButton::clicked, this, &Dashboard::onUploadClicked);
    connect(m_btnNewFolder, &QPushButton::clicked, this, &Dashboard::onNewFolderClicked);
    connect(m_btnRecentNav, &QPushButton::clicked, this, &Dashboard::onShowRecentClicked);
    connect(m_btnLocalNav, &QPushButton::clicked, this, &Dashboard::onShowLocalClicked);

    // ==========================================
    // RIGHT COLUMN: FILE MANAGER AREA
    // ==========================================
    QWidget* mainContent = new QWidget(this);
    mainContent->setObjectName("MainContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(mainContent);
    contentLayout->setContentsMargins(40, 20, 40, 20);
    contentLayout->setSpacing(20);

    QHBoxLayout* headerLayout = new QHBoxLayout();
    m_pageTitle = new QLabel("MiniCAD Local", mainContent);
    m_pageTitle->setObjectName("PageTitle");

    m_searchBox = new QLineEdit(mainContent);
    m_searchBox->setPlaceholderText("Search drawings...");
    m_searchBox->setFixedWidth(300);
    m_searchBox->setClearButtonEnabled(true);

    headerLayout->addWidget(m_pageTitle);
    headerLayout->addStretch();
    headerLayout->addWidget(m_searchBox);
    contentLayout->addLayout(headerLayout);

    m_fileTable = new QTableWidget(0, 6, mainContent);
    m_fileTable->setHorizontalHeaderLabels(
        { "File Type", "Name", "Date Modified", "Size", "Owner", "Location" });
    m_fileTable->horizontalHeader()->setStretchLastSection(true);
    m_fileTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_fileTable->verticalHeader()->setVisible(false);
    m_fileTable->setShowGrid(false);
    m_fileTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_fileTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_fileTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_fileTable->setFocusPolicy(Qt::NoFocus);

    connect(m_searchBox, &QLineEdit::textChanged, this, &Dashboard::filterFiles);
    connect(m_fileTable, &QTableWidget::cellDoubleClicked, this, &Dashboard::onTableDoubleClicked);

    contentLayout->addWidget(m_fileTable);
    mainLayout->addWidget(mainContent);
}

void Dashboard::refreshFileList()
{
    m_fileTable->setRowCount(0);

    if (m_projectManager == nullptr)
    {
        return;
    }

    if (m_viewMode == ViewMode::RecentFiles)
    {
        m_pageTitle->setText("Recent Drawings");
        const QStringList recents = m_projectManager->recentFiles();
        for (const QString& path : recents)
        {
            const QFileInfo info(path);
            if (!info.exists())
            {
                continue;
            }
            addFileRow("JSON Drawing",
                       info.fileName(),
                       info.lastModified().toString("yyyy-MM-dd HH:mm"),
                       formatFileSize(info.size()),
                       "Local",
                       info.absolutePath(),
                       info.absoluteFilePath(),
                       false);
        }
    }
    else
    {
        if (m_currentDir.isEmpty() || !QDir(m_currentDir).exists() ||
            !IO::ProjectManager::isPathInsideDirectory(m_currentDir, m_projectManager->workspaceRoot()))
        {
            m_projectManager->ensureWorkspaceExists();
            m_currentDir = m_projectManager->workspaceRoot();
        }

        const QDir rootDir(m_projectManager->workspaceRoot());
        const QString relPath = rootDir.relativeFilePath(m_currentDir);
        m_pageTitle->setText(relPath == "." ? "MiniCAD Local" : ("MiniCAD Local / " + relPath));

        // Parent folder navigation entry when inside a subfolder
        if (relPath != ".")
        {
            QDir parentDir(m_currentDir);
            if (parentDir.cdUp() &&
                IO::ProjectManager::isPathInsideDirectory(parentDir.absolutePath(), m_projectManager->workspaceRoot()))
            {
                addFileRow("Folder", "..", "-", "-", "Local", "Parent Folder", parentDir.absolutePath(), true);
            }
        }

        const QDir dir(m_currentDir);
        const QFileInfoList subDirs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo& info : subDirs)
        {
            addFileRow("Folder",
                       info.fileName(),
                       info.lastModified().toString("yyyy-MM-dd HH:mm"),
                       "-",
                       "Local",
                       "Workspace",
                       info.absoluteFilePath(),
                       true);
        }

        const QFileInfoList drawings =
            dir.entryInfoList({ "*.json" }, QDir::Files, QDir::Time);
        for (const QFileInfo& info : drawings)
        {
            addFileRow("JSON Drawing",
                       info.fileName(),
                       info.lastModified().toString("yyyy-MM-dd HH:mm"),
                       formatFileSize(info.size()),
                       "Local",
                       "Workspace",
                       info.absoluteFilePath(),
                       false);
        }
    }

    if (m_searchBox != nullptr && !m_searchBox->text().isEmpty())
    {
        filterFiles(m_searchBox->text());
    }
}

void Dashboard::addFileRow(const QString& fileType,
                           const QString& name,
                           const QString& dateModified,
                           const QString& size,
                           const QString& owner,
                           const QString& shared,
                           const QString& fullPath,
                           bool isDirectory)
{
    const int row = m_fileTable->rowCount();
    m_fileTable->insertRow(row);

    auto* typeItem = new QTableWidgetItem(fileType);
    auto* nameItem = new QTableWidgetItem(name);
    nameItem->setData(kRoleFullPath, fullPath);
    nameItem->setData(kRoleIsDir, isDirectory);

    m_fileTable->setItem(row, 0, typeItem);
    m_fileTable->setItem(row, 1, nameItem);
    m_fileTable->setItem(row, 2, new QTableWidgetItem(dateModified));
    m_fileTable->setItem(row, 3, new QTableWidgetItem(size));
    m_fileTable->setItem(row, 4, new QTableWidgetItem(owner));
    m_fileTable->setItem(row, 5, new QTableWidgetItem(shared));
}

void Dashboard::filterFiles(const QString& keyword)
{
    const QString trimmed = keyword.trimmed();
    for (int row = 0; row < m_fileTable->rowCount(); ++row)
    {
        QTableWidgetItem* nameItem = m_fileTable->item(row, 1);
        const bool match = trimmed.isEmpty() ||
                           (nameItem != nullptr && nameItem->text().contains(trimmed, Qt::CaseInsensitive));
        m_fileTable->setRowHidden(row, !match);
    }
}

void Dashboard::onUploadClicked()
{
    const QString startDir = m_currentDir.isEmpty() ? QDir::homePath() : m_currentDir;
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Open or Import Drawing",
        startDir,
        "MiniCAD JSON Drawings (*.json)");
    if (filePath.isEmpty())
    {
        return;
    }

    if (m_projectManager != nullptr && m_viewMode == ViewMode::LocalFolder &&
        !IO::ProjectManager::isPathInsideDirectory(filePath, m_projectManager->workspaceRoot()))
    {
        QString importedPath;
        QString err;
        if (m_projectManager->importDrawingFile(filePath, m_currentDir, &importedPath, &err))
        {
            refreshFileList();
            emit requestOpenDrawing(importedPath);
            return;
        }
        QMessageBox::warning(this, "Import Failed", err);
        return;
    }

    emit requestOpenDrawing(filePath);
}

void Dashboard::onNewFolderClicked()
{
    if (m_projectManager == nullptr)
    {
        return;
    }
    if (m_viewMode != ViewMode::LocalFolder)
    {
        onShowLocalClicked();
    }

    bool ok = false;
    const QString folderName = QInputDialog::getText(
        this,
        "New Folder",
        "Folder name:",
        QLineEdit::Normal,
        "",
        &ok);
    if (!ok)
    {
        return;
    }

    QString err;
    if (!m_projectManager->createFolder(m_currentDir, folderName, &err))
    {
        QMessageBox::warning(this, "Cannot Create Folder", err);
        return;
    }
    refreshFileList();
}

void Dashboard::onShowRecentClicked()
{
    m_viewMode = ViewMode::RecentFiles;
    updateNavigationStyles();
    refreshFileList();
}

void Dashboard::onShowLocalClicked()
{
    m_viewMode = ViewMode::LocalFolder;
    updateNavigationStyles();
    refreshFileList();
}

void Dashboard::onTableDoubleClicked(int row, int /*column*/)
{
    QTableWidgetItem* nameItem = m_fileTable->item(row, 1);
    if (nameItem == nullptr)
    {
        return;
    }

    const QString fullPath = nameItem->data(kRoleFullPath).toString();
    const bool isDir = nameItem->data(kRoleIsDir).toBool();
    if (fullPath.isEmpty())
    {
        return;
    }

    if (isDir)
    {
        if (m_projectManager != nullptr &&
            IO::ProjectManager::isPathInsideDirectory(fullPath, m_projectManager->workspaceRoot()))
        {
            m_currentDir = fullPath;
            refreshFileList();
        }
    }
    else
    {
        emit requestOpenDrawing(fullPath);
    }
}

void Dashboard::updateNavigationStyles()
{
    if (m_btnRecentNav != nullptr)
    {
        m_btnRecentNav->setChecked(m_viewMode == ViewMode::RecentFiles);
    }
    if (m_btnLocalNav != nullptr)
    {
        m_btnLocalNav->setChecked(m_viewMode == ViewMode::LocalFolder);
    }
}

void Dashboard::setupDarkTheme()
{
    const QString style = R"(
        QWidget#Sidebar {
            background-color: #222C37;
            border-right: 1px solid #192028;
        }
        QWidget#MainContent {
            background-color: #2D3A48;
        }
        QLabel { color: #D3D8DE; font-size: 14px; }
        QLabel#Logo { font-size: 20px; font-weight: bold; color: #FFFFFF; }
        QLabel#PageTitle { font-size: 16px; font-weight: bold; color: #FFFFFF; }

        QPushButton {
            background-color: transparent;
            color: #FFFFFF;
            border: 1px solid #5C6A79;
            padding: 8px;
            text-align: left;
            border-radius: 4px;
        }
        QPushButton:hover { background-color: #3B4B5C; }
        QPushButton:pressed { background-color: #4A5D72; }

        QPushButton#NavButton {
            border: none;
            color: #D3D8DE;
            padding: 6px 8px;
        }
        QPushButton#NavButton:checked {
            background-color: #3B4B5C;
            color: #FFFFFF;
            font-weight: bold;
        }

        QLineEdit {
            background-color: transparent;
            color: #FFFFFF;
            border: none;
            border-bottom: 1px solid #5C6A79;
            padding: 5px;
        }
        QLineEdit:focus {
            border-bottom: 1px solid #4DA6FF;
        }

        QTableWidget {
            background-color: transparent;
            color: #FFFFFF;
            border: none;
            selection-background-color: #3B4B5C;
            selection-color: #FFFFFF;
        }
        QHeaderView::section {
            background-color: #3B4B5C;
            color: #D3D8DE;
            padding: 8px;
            border: none;
            text-align: left;
        }
        QTableWidget::item { border-bottom: 1px solid #3B4B5C; padding: 10px; }
        QTableWidget::item:selected { background-color: #3B4B5C; }
    )";

    setStyleSheet(style);
}
