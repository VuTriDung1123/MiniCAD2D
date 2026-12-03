#pragma once

#include "Core/Document.h"
#include "UI/States/ICanvasState.h"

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
    explicit Workspace(QWidget* parent = nullptr);
    ~Workspace() override;

    void newDrawing();
    void prepareForHide();

    Core::Document* document() const { return m_document.get(); }
    CadCanvasView* canvasView() const { return m_canvasView; }

public slots:
    void setToolMode(ToolMode mode);
    void executeCommand(const QString& rawCommand);
    void appendConsoleLog(const QString& message);

signals:
    void requestBackToDashboard();

private slots:
    void updateCursorCoordinates(const QPointF& scenePos);
    void updateZoomIndicator(double zoomFactor);
    void onCommandEntered();
    void syncInspectorPanels();

private:
    void setupUI();
    void setupDarkTheme();

    std::unique_ptr<Core::Document> m_document;
    CadCanvasView* m_canvasView = nullptr;

    QToolBar* m_topToolBar = nullptr;
    QActionGroup* m_toolActionGroup = nullptr;
    QHash<ToolMode, QAction*> m_toolActions;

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
