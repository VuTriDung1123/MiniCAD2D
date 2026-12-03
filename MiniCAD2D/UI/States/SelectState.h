#pragma once

#include "Core/Shape.h"
#include "UI/States/ICanvasState.h"

#include <QPointF>
#include <QRectF>
#include <memory>
#include <utility>
#include <vector>

class SelectState : public ICanvasState
{
public:
    ToolMode toolMode() const override { return ToolMode::Select; }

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
    enum class DragMode
    {
        None,
        Marquee,
        Move,
        Rotate,
        Scale
    };

    enum class HandleKind
    {
        None,
        TopLeft,
        TopRight,
        BottomRight,
        BottomLeft,
        Rotate
    };

    HandleKind hitTestHandle(const CadCanvasView* view, const QPointF& scenePos) const;
    QPointF handleScenePosition(const CadCanvasView* view, const QRectF& bounds, HandleKind kind) const;
    QPointF oppositeCorner(const QRectF& bounds, HandleKind kind) const;

    void captureSelectionSnapshots(const CadCanvasView* view);
    void restoreSelectionSnapshots(CadCanvasView* view);
    void applySnapshotTransform(CadCanvasView* view, const Core::Matrix3x3& matrix);

    DragMode m_dragMode = DragMode::None;
    HandleKind m_activeHandle = HandleKind::None;
    QPointF m_dragStartScene;
    QPointF m_currentScene;
    QRectF m_initialBounds;
    QPointF m_pivot;
    double m_startAngleDeg = 0.0;
    double m_lastAngleDeltaDeg = 0.0;
    double m_lastScaleX = 1.0;
    double m_lastScaleY = 1.0;
    bool m_didModify = false;

    std::vector<std::pair<std::shared_ptr<Core::Shape>, std::shared_ptr<Core::Shape>>> m_snapshots;
};
