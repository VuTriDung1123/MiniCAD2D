#pragma once

#include "UI/States/ICanvasState.h"

class SelectState : public ICanvasState
{
public:
    ToolMode toolMode() const override { return ToolMode::Select; }

    void onEnter(CadCanvasView* view) override;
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
};
