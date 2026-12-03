#pragma once

#include "Commands/HistoryManager.h"
#include "Core/Document.h"
#include "IO/ProjectManager.h"
#include "UI/States/ICanvasState.h"
#include "UI/ThemeManager.h"

#include <QHash>
#include <QMainWindow>
#include <QPointF>
#include <QString>
#include <memory>

class CadCanvasView;
class LayersPanel;
class PropertiesPanel;
class QAction;
class QActionGroup;
class QDockWidget;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QToolBar;

class Workspace : public QMainWindow
{
    Q_OBJECT

public:
    explicit Workspace(IO::ProjectManager* projectManager = nullptr, QWidget* parent = nullptr);
    ~Workspace() override;

    void newDrawing();
    bool openDrawing(const QString& filePath);
    bool saveDrawing(bool saveAs = false);
    bool confirmDiscardIfDirty();
    void prepareForHide();
    void applyTheme(AppTheme theme);

    Core::Document* document() const { return m_document.get(); }
    CadCanvasView* canvasView() const { return m_canvasView; }
    Commands::HistoryManager* historyManager() const { return m_history.get(); }

public slots:
    void setToolMode(ToolMode mode);
    void executeCommand(const QString& rawCommand);
    void appendConsoleLog(const QString& message);
    void performUndo();
    void performRedo();
    void openDrawingDialog();

signals:
    void requestBackToDashboard();
    void documentTitleChanged(const QString& title);
    void requestToggleTheme();

private slots:
    void updateCursorCoordinates(const QPointF& scenePos);
    void updateZoomIndicator(double zoomFactor);
    void onCommandEntered();
    void syncInspectorPanels();
    void updateHistoryActions();
    void onBackToDashboardClicked();

private:
    void setupUI();
    void notifyTitleChanged();

    IO::ProjectManager* m_projectManager = nullptr;
    std::unique_ptr<Core::Document> m_document;
    std::unique_ptr<Commands::HistoryManager> m_history;
    CadCanvasView* m_canvasView = nullptr;

    QToolBar* m_topToolBar = nullptr;
    QActionGroup* m_toolActionGroup = nullptr;
    QHash<ToolMode, QAction*> m_toolActions;
    QAction* m_undoAction = nullptr;
    QAction* m_redoAction = nullptr;
    QAction* m_themeAction = nullptr;

    QDockWidget* m_leftSidebar = nullptr;
    LayersPanel* m_layersPanel = nullptr;
    PropertiesPanel* m_propertiesPanel = nullptr;

    QDockWidget* m_bottomConsole = nullptr;
    QPlainTextEdit* m_cmdLog = nullptr;
    QLineEdit* m_cmdInput = nullptr;

    QLabel* m_toolStatusLabel = nullptr;
    QLabel* m_coordStatusLabel = nullptr;
    QLabel* m_zoomStatusLabel = nullptr;
};
