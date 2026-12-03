#pragma once

#include "Core/Document.h"
#include "Core/Shape.h"
#include "UI/States/ICanvasState.h"

#include <QGraphicsView>
#include <QHash>
#include <QPoint>
#include <QPointF>
#include <QString>
#include <memory>

class QGraphicsScene;
class ShapeGraphicsItem;

class CadCanvasView : public QGraphicsView
{
    Q_OBJECT

public:
    static constexpr double kMinZoom = 0.05;
    static constexpr double kMaxZoom = 50.0;

    explicit CadCanvasView(QWidget* parent = nullptr);
    ~CadCanvasView() override;

    void setDocument(Core::Document* document);
    Core::Document* document() const { return m_document; }

    // State Pattern management
    void setState(std::unique_ptr<ICanvasState> state);
    ICanvasState* currentState() const { return m_state.get(); }
    ToolMode currentToolMode() const;
    void cancelCurrentState();

    // Active drawing style
    const Core::ShapeStyle& activeStyle() const { return m_activeStyle; }
    void setActiveStyle(const Core::ShapeStyle& style) { m_activeStyle = style; }

    // Document & scene synchronization
    void rebuildFromDocument();
    bool commitNewShape(const std::shared_ptr<Core::Shape>& shape);
    ShapeGraphicsItem* addShapeItem(const std::shared_ptr<Core::Shape>& shape);
    bool removeShapeItem(const QString& shapeId);
    ShapeGraphicsItem* findShapeItem(const QString& shapeId) const;
    void refreshLayerVisibility();

    // Viewport & overlay helpers
    void resetView();
    double currentZoom() const;
    double pickToleranceInScene() const;
    void invalidateOverlay();
    void emitStatusMessage(const QString& message);

signals:
    void cursorScenePosChanged(const QPointF& scenePos);
    void zoomChanged(double zoomFactor);
    void shapeCreated(const std::shared_ptr<Core::Shape>& shape);
    void statusMessage(const QString& message);
    void requestToolMode(ToolMode mode);

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void beginPan(const QPoint& screenPos);
    void endPan();

    QGraphicsScene* m_scene = nullptr;
    Core::Document* m_document = nullptr;
    QHash<QString, ShapeGraphicsItem*> m_shapeItems;

    std::unique_ptr<ICanvasState> m_state;
    Core::ShapeStyle m_activeStyle;

    bool m_isPanning = false;
    bool m_spacePressed = false;
    QPoint m_lastPanPos;
    Qt::CursorShape m_cursorBeforePan = Qt::ArrowCursor;
};
