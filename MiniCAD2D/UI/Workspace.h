#pragma once

#include "Core/Document.h"

#include <QMainWindow>
#include <QPointF>
#include <memory>

class CadCanvasView;
class QAction;
class QActionGroup;
class QDockWidget;
class QLabel;
class QLineEdit;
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

signals:
    void requestBackToDashboard();

private slots:
    void updateCursorCoordinates(const QPointF& scenePos);
    void updateZoomIndicator(double zoomFactor);

private:
    void setupUI();
    void setupDarkTheme();

    std::unique_ptr<Core::Document> m_document;
    CadCanvasView* m_canvasView = nullptr;

    QToolBar* m_topToolBar = nullptr;
    QActionGroup* m_toolActionGroup = nullptr;
    QAction* m_selectAction = nullptr;

    QDockWidget* m_leftSidebar = nullptr;
    QDockWidget* m_bottomConsole = nullptr;
    QLineEdit* m_cmdInput = nullptr;

    QLabel* m_toolStatusLabel = nullptr;
    QLabel* m_coordStatusLabel = nullptr;
    QLabel* m_zoomStatusLabel = nullptr;
};
