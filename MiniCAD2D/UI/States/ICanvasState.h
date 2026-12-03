#pragma once

#include <QPointF>
#include <QString>
#include <Qt>

class CadCanvasView;
class QPainter;

enum class ToolMode
{
    Select,
    Line,
    Rectangle,
    Circle,
    Polygon,
    Move,
    Rotate,
    Scale
};

inline QString toolModeToString(ToolMode mode)
{
    switch (mode)
    {
    case ToolMode::Select:
        return "Select";
    case ToolMode::Line:
        return "Line";
    case ToolMode::Rectangle:
        return "Rectangle";
    case ToolMode::Circle:
        return "Circle";
    case ToolMode::Polygon:
        return "Polygon";
    case ToolMode::Move:
        return "Move";
    case ToolMode::Rotate:
        return "Rotate";
    case ToolMode::Scale:
        return "Scale";
    }
    return "Select";
}

class ICanvasState
{
public:
    virtual ~ICanvasState() = default;

    virtual ToolMode toolMode() const = 0;
    virtual QString name() const { return toolModeToString(toolMode()); }

    virtual void onEnter(CadCanvasView* /*view*/) {}
    virtual void onExit(CadCanvasView* /*view*/) {}

    virtual void onMousePress(CadCanvasView* view,
                              const QPointF& scenePos,
                              Qt::MouseButton button,
                              Qt::KeyboardModifiers modifiers) = 0;
    virtual void onMouseMove(CadCanvasView* view,
                             const QPointF& scenePos,
                             Qt::KeyboardModifiers modifiers) = 0;
    virtual void onMouseRelease(CadCanvasView* view,
                                const QPointF& scenePos,
                                Qt::MouseButton button,
                                Qt::KeyboardModifiers modifiers) = 0;
    virtual void onMouseDoubleClick(CadCanvasView* /*view*/,
                                    const QPointF& /*scenePos*/,
                                    Qt::MouseButton /*button*/) {}
    virtual void onKeyPress(CadCanvasView* /*view*/,
                            int /*key*/,
                            Qt::KeyboardModifiers /*modifiers*/) {}

    virtual void paintOverlay(QPainter* /*painter*/, const CadCanvasView* /*view*/) const {}
    virtual void cancel(CadCanvasView* /*view*/) {}
};
