#include "UI/Dashboard.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

Dashboard::Dashboard(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    setupDarkTheme();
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
    sidebarLayout->setSpacing(15);

    QLabel* logoLabel = new QLabel("MiniCAD", sidebar);
    logoLabel->setObjectName("Logo");
    sidebarLayout->addWidget(logoLabel);
    sidebarLayout->addSpacing(20);

    m_btnNewDrawing = new QPushButton("New Drawing", sidebar);
    m_btnUpload = new QPushButton("Upload...", sidebar);
    m_btnNewFolder = new QPushButton("New Folder", sidebar);

    sidebarLayout->addWidget(m_btnNewDrawing);
    sidebarLayout->addWidget(m_btnUpload);
    sidebarLayout->addWidget(m_btnNewFolder);
    sidebarLayout->addSpacing(20);

    sidebarLayout->addWidget(new QLabel("Recent", sidebar));
    QLabel* activeMenu = new QLabel("MiniCAD Local", sidebar);
    activeMenu->setObjectName("ActiveMenu");
    sidebarLayout->addWidget(activeMenu);

    sidebarLayout->addStretch();
    sidebarLayout->addWidget(new QLabel("Mini CAD 2D v0.1", sidebar));

    mainLayout->addWidget(sidebar);

    connect(m_btnNewDrawing, &QPushButton::clicked, this, &Dashboard::requestNewDrawing);

    // ==========================================
    // RIGHT COLUMN: FILE MANAGER AREA
    // ==========================================
    QWidget* mainContent = new QWidget(this);
    mainContent->setObjectName("MainContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(mainContent);
    contentLayout->setContentsMargins(40, 20, 40, 20);
    contentLayout->setSpacing(20);

    QHBoxLayout* headerLayout = new QHBoxLayout();
    QLabel* pageTitle = new QLabel("Recent Drawings", mainContent);
    pageTitle->setObjectName("PageTitle");

    m_searchBox = new QLineEdit(mainContent);
    m_searchBox->setPlaceholderText("Search current folder...");
    m_searchBox->setFixedWidth(300);
    m_searchBox->setClearButtonEnabled(true);

    headerLayout->addWidget(pageTitle);
    headerLayout->addStretch();
    headerLayout->addWidget(m_searchBox);
    contentLayout->addLayout(headerLayout);

    m_fileTable = new QTableWidget(0, 6, mainContent);
    m_fileTable->setHorizontalHeaderLabels(
        { "File Type", "Name", "Date Modified", "Size", "Owner", "Shared" });
    m_fileTable->horizontalHeader()->setStretchLastSection(true);
    m_fileTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_fileTable->verticalHeader()->setVisible(false);
    m_fileTable->setShowGrid(false);
    m_fileTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_fileTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_fileTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_fileTable->setFocusPolicy(Qt::NoFocus);

    // Populate initial sample row with all columns initialized (no nullptr cells)
    addFileRow("Folder", "Samples", "-", "-", "Local", "No");

    connect(m_searchBox, &QLineEdit::textChanged, this, &Dashboard::filterFiles);

    contentLayout->addWidget(m_fileTable);
    mainLayout->addWidget(mainContent);
}

void Dashboard::addFileRow(const QString& fileType,
                           const QString& name,
                           const QString& dateModified,
                           const QString& size,
                           const QString& owner,
                           const QString& shared)
{
    const int row = m_fileTable->rowCount();
    m_fileTable->insertRow(row);
    m_fileTable->setItem(row, 0, new QTableWidgetItem(fileType));
    m_fileTable->setItem(row, 1, new QTableWidgetItem(name));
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
        QLabel#ActiveMenu { background-color: #3B4B5C; padding: 5px; border-radius: 3px; }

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
