#pragma once

#include <QString>
#include <QStringList>

namespace IO
{

class ProjectManager
{
public:
    static constexpr int kMaxRecentFiles = 20;

    ProjectManager();

    QString workspaceRoot() const { return m_workspaceRoot; }
    void setWorkspaceRoot(const QString& rootDir);
    bool ensureWorkspaceExists() const;

    // Security validation helpers
    static bool isValidEntryName(const QString& name);
    static bool isPathInsideDirectory(const QString& candidatePath, const QString& rootDir);

    bool createFolder(const QString& currentDir,
                      const QString& folderName,
                      QString* errorOut = nullptr) const;
    bool importDrawingFile(const QString& sourceJsonPath,
                           const QString& targetDir,
                           QString* importedPathOut = nullptr,
                           QString* errorOut = nullptr) const;

    QStringList recentFiles() const;
    void addRecentFile(const QString& filePath) const;

private:
    QString m_workspaceRoot;
};

} // namespace IO
