#pragma once

#include "Core/Document.h"
#include "Core/Shape.h"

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

    void setDocument(Core::Document* document);
    Core::Document* document() const { return m_document; }

    void rebuildFromDocument();
    ShapeGraphicsItem* addShapeItem(const std::shared_ptr<Core::Shape>& shape);
    bool removeShapeItem(const QString& shapeId);
    ShapeGraphicsItem* findShapeItem(const QString& shapeId) const;
    void refreshLayerVisibility();

    void resetView();
    double currentZoom() const;

signals:
    void cursorScenePosChanged(const QPointF& scenePos);
    void zoomChanged(double zoomFactor);

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void beginPan(const QPoint& screenPos);
    void endPan();

    QGraphicsScene* m_scene = nullptr;
    Core::Document* m_document = nullptr;
    QHash<QString, ShapeGraphicsItem*> m_shapeItems;

    bool m_isPanning = false;
    bool m_spacePressed = false;
    QPoint m_lastPanPos;
};
