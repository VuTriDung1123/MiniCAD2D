#pragma once

#include "UI/States/ICanvasState.h"

#include <vector>

class DrawPolygonState : public ICanvasState
{
public:
    ToolMode toolMode() const override { return ToolMode::Polygon; }

    void onEnter(CadCanvasView* view) override;
    void onExit(CadCanvasView* view) override;

    void onMousePress(CadCanvasView* view,
                      const QPointF& scenePos,
                      Qt::MouseButton button,
                      Qt::KeyboardModifiers modifiers) override;
    void onMouseMove(CadCanvasView* view,
                     const QPointF& scenePos,
                     Qt::KeyboardModifiers modifiers) override;
    void onMouseRelease(CadCanvasView* view,
                        const QPointF& scenePos,
                        Qt::MouseButton button,
                        Qt::KeyboardModifiers modifiers) override;
    void onMouseDoubleClick(CadCanvasView* view,
                            const QPointF& scenePos,
                            Qt::MouseButton button) override;
    void onKeyPress(CadCanvasView* view,
                    int key,
                    Qt::KeyboardModifiers modifiers) override;

    void paintOverlay(QPainter* painter, const CadCanvasView* view) const override;
    void cancel(CadCanvasView* view) override;

private:
    void finishPolygon(CadCanvasView* view);

    std::vector<QPointF> m_vertices;
    QPointF m_currentPoint;
    bool m_hasCursor = false;
};
