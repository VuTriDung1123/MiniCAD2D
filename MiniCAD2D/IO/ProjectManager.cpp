#include "IO/ProjectManager.h"
#include "Core/Document.h"
#include "IO/JsonSerializer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>

namespace IO
{

namespace
{

void setError(QString* errorOut, const QString& message)
{
    if (errorOut != nullptr)
    {
        *errorOut = message;
    }
}

const QSet<QString>& windowsReservedNames()
{
    static const QSet<QString> kReserved = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };
    return kReserved;
}

} // namespace

ProjectManager::ProjectManager()
{
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    m_workspaceRoot = QDir::cleanPath(
        (docs.isEmpty() ? QDir::homePath() : docs) + "/MiniCAD2D");
    ensureWorkspaceExists();
}

void ProjectManager::setWorkspaceRoot(const QString& rootDir)
{
    m_workspaceRoot = QDir::cleanPath(QFileInfo(rootDir).absoluteFilePath());
    ensureWorkspaceExists();
}

bool ProjectManager::ensureWorkspaceExists() const
{
    QDir dir(m_workspaceRoot);
    if (dir.exists())
    {
        return true;
    }
    return dir.mkpath(".");
}

bool ProjectManager::isValidEntryName(const QString& name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 128)
    {
        return false;
    }
    if (trimmed == "." || trimmed == "..")
    {
        return false;
    }
    if (trimmed.endsWith('.') || trimmed.endsWith(' '))
    {
        return false;
    }

    // Disallow path separators, Windows illegal filename characters, and control characters
    static const QRegularExpression kForbidden(R"([<>:"/\\|?*\x00-\x1F])");
    if (kForbidden.match(trimmed).hasMatch())
    {
        return false;
    }

    // Disallow Windows reserved device names (with or without extension)
    const QString baseName = trimmed.section('.', 0, 0).toUpper();
    if (windowsReservedNames().contains(baseName))
    {
        return false;
    }

    return true;
}

bool ProjectManager::isPathInsideDirectory(const QString& candidatePath, const QString& rootDir)
{
    const QFileInfo rootInfo(rootDir);
    const QString resolvedRoot = rootInfo.exists()
                                     ? QDir::cleanPath(rootInfo.canonicalFilePath())
                                     : QDir::cleanPath(rootInfo.absoluteFilePath());

    const QFileInfo candInfo(candidatePath);
    const QString resolvedCand = candInfo.exists()
                                     ? QDir::cleanPath(candInfo.canonicalFilePath())
                                     : QDir::cleanPath(candInfo.absoluteFilePath());

    if (resolvedRoot.isEmpty() || resolvedCand.isEmpty())
    {
        return false;
    }

    // Case-insensitive prefix check on Windows
#ifdef Q_OS_WIN
    const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity cs = Qt::CaseSensitive;
#endif

    if (resolvedCand.compare(resolvedRoot, cs) == 0)
    {
        return true;
    }

    const QString rootWithSlash = resolvedRoot.endsWith('/') ? resolvedRoot : (resolvedRoot + '/');
    return resolvedCand.startsWith(rootWithSlash, cs);
}

bool ProjectManager::createFolder(const QString& currentDir,
                                  const QString& folderName,
                                  QString* errorOut) const
{
    if (!isValidEntryName(folderName))
    {
        setError(errorOut, "Invalid folder name. Avoid special characters, '..', or reserved names.");
        return false;
    }

    if (!isPathInsideDirectory(currentDir, m_workspaceRoot))
    {
        setError(errorOut, "Target directory is outside the workspace.");
        return false;
    }

    const QString candidate = QDir::cleanPath(currentDir + "/" + folderName.trimmed());
    if (!isPathInsideDirectory(candidate, m_workspaceRoot))
    {
        setError(errorOut, "Path traversal detected.");
        return false;
    }

    QDir dir(currentDir);
    if (dir.exists(folderName.trimmed()))
    {
        setError(errorOut, "A folder with that name already exists.");
        return false;
    }

    if (!dir.mkdir(folderName.trimmed()))
    {
        setError(errorOut, "Failed to create folder on disk.");
        return false;
    }
    return true;
}

bool ProjectManager::importDrawingFile(const QString& sourceJsonPath,
                                       const QString& targetDir,
                                       QString* importedPathOut,
                                       QString* errorOut) const
{
    const QFileInfo srcInfo(sourceJsonPath);
    if (!srcInfo.exists() || !srcInfo.isFile())
    {
        setError(errorOut, "Source file does not exist.");
        return false;
    }
    if (srcInfo.suffix().compare("json", Qt::CaseInsensitive) != 0)
    {
        setError(errorOut, "Only .json drawing files are supported.");
        return false;
    }

    // Validate JSON schema before copying into workspace
    Core::Document validated;
    if (!JsonSerializer::loadFromFile(sourceJsonPath, validated, errorOut))
    {
        return false;
    }

    if (!isPathInsideDirectory(targetDir, m_workspaceRoot))
    {
        setError(errorOut, "Target directory is outside the workspace.");
        return false;
    }

    const QString fileName = srcInfo.fileName();
    if (!isValidEntryName(fileName))
    {
        setError(errorOut, "Source file name is invalid.");
        return false;
    }

    QString destPath = QDir::cleanPath(targetDir + "/" + fileName);
    int suffix = 1;
    while (QFileInfo::exists(destPath))
    {
        const QString altName = QString("%1_%2.json").arg(srcInfo.completeBaseName()).arg(suffix++);
        destPath = QDir::cleanPath(targetDir + "/" + altName);
    }

    if (!isPathInsideDirectory(destPath, m_workspaceRoot))
    {
        setError(errorOut, "Destination path escapes workspace.");
        return false;
    }

    if (!QFile::copy(srcInfo.absoluteFilePath(), destPath))
    {
        setError(errorOut, "Failed to copy drawing into workspace.");
        return false;
    }

    if (importedPathOut != nullptr)
    {
        *importedPathOut = destPath;
    }
    return true;
}

QStringList ProjectManager::recentFiles() const
{
    QSettings settings("MiniCAD2D", "MiniCAD2D");
    const QStringList stored = settings.value("recentFiles").toStringList();
    QStringList existing;
    for (const QString& path : stored)
    {
        if (QFileInfo::exists(path) && !existing.contains(path))
        {
            existing.append(path);
        }
    }
    return existing;
}

void ProjectManager::addRecentFile(const QString& filePath) const
{
    const QString clean = QDir::cleanPath(QFileInfo(filePath).absoluteFilePath());
    if (clean.isEmpty() || !QFileInfo::exists(clean))
    {
        return;
    }

    QStringList files = recentFiles();
    files.removeAll(clean);
    files.prepend(clean);
    while (files.size() > kMaxRecentFiles)
    {
        files.removeLast();
    }

    QSettings settings("MiniCAD2D", "MiniCAD2D");
    settings.setValue("recentFiles", files);
}

} // namespace IO
