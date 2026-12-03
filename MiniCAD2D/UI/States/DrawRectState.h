#pragma once

#include "UI/States/ICanvasState.h"

class DrawRectState : public ICanvasState
{
public:
    ToolMode toolMode() const override { return ToolMode::Rectangle; }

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

    void paintOverlay(QPainter* painter, const CadCanvasView* view) const override;
    void cancel(CadCanvasView* view) override;

private:
    void finishRect(CadCanvasView* view, const QPointF& endPos);

    bool m_isDrawing = false;
    bool m_dragged = false;
    QPointF m_startPoint;
    QPointF m_currentPoint;
};
