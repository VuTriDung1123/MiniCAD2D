#include "UI/States/SelectState.h"
#include "UI/CadCanvasView.h"

void SelectState::onEnter(CadCanvasView* view)
{
    if (view != nullptr)
    {
        view->setCursor(Qt::ArrowCursor);
        view->emitStatusMessage("SELECT: Ready. Pick a drawing tool or type a command (L, R, C, P).");
    }
}

void SelectState::onMousePress(CadCanvasView* /*view*/,
                               const QPointF& /*scenePos*/,
                               Qt::MouseButton /*button*/,
                               Qt::KeyboardModifiers /*modifiers*/)
{
}

void SelectState::onMouseMove(CadCanvasView* /*view*/,
                              const QPointF& /*scenePos*/,
                              Qt::KeyboardModifiers /*modifiers*/)
{
}

void SelectState::onMouseRelease(CadCanvasView* /*view*/,
                                 const QPointF& /*scenePos*/,
                                 Qt::MouseButton /*button*/,
                                 Qt::KeyboardModifiers /*modifiers*/)
{
}
