#pragma once

#include "IO/ProjectManager.h"
#include "UI/ThemeManager.h"

#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(IO::ProjectManager* projectManager = nullptr, QWidget* parent = nullptr);

    void refreshFileList();
    void applyTheme(AppTheme theme);

signals:
    void requestNewDrawing();
    void requestOpenDrawing(const QString& filePath);
    void requestToggleTheme();

private slots:
    void filterFiles(const QString& keyword);
    void onUploadClicked();
    void onNewFolderClicked();
    void onShowRecentClicked();
    void onShowLocalClicked();
    void onTableDoubleClicked(int row, int column);

private:
    enum class ViewMode
    {
        LocalFolder,
        RecentFiles
    };

    void setupUI();
    void updateNavigationStyles();
    void addFileRow(const QString& fileType,
                    const QString& name,
                    const QString& dateModified,
                    const QString& size,
                    const QString& owner,
                    const QString& shared,
                    const QString& fullPath,
                    bool isDirectory);

    IO::ProjectManager* m_projectManager = nullptr;
    ViewMode m_viewMode = ViewMode::LocalFolder;
    QString m_currentDir;

    QPushButton* m_btnNewDrawing = nullptr;
    QPushButton* m_btnUpload = nullptr;
    QPushButton* m_btnNewFolder = nullptr;
    QPushButton* m_btnRecentNav = nullptr;
    QPushButton* m_btnLocalNav = nullptr;
    QPushButton* m_btnThemeToggle = nullptr;
    QLabel* m_pageTitle = nullptr;
    QLineEdit* m_searchBox = nullptr;
    QTableWidget* m_fileTable = nullptr;
};
