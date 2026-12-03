#pragma once

#include "Core/Shape.h"
#include "UI/States/ICanvasState.h"

#include <QPointF>
#include <memory>
#include <utility>
#include <vector>

class TransformState : public ICanvasState
{
public:
    explicit TransformState(ToolMode mode);

    ToolMode toolMode() const override { return m_mode; }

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
    void captureSelectionSnapshots(const CadCanvasView* view);
    void restoreSelectionSnapshots(CadCanvasView* view);
    void applySnapshotTransform(CadCanvasView* view, const Core::Matrix3x3& matrix);

    ToolMode m_mode;
    bool m_isDragging = false;
    bool m_didModify = false;
    QPointF m_dragStartScene;
    QPointF m_currentScene;
    QPointF m_pivot;
    double m_startAngleDeg = 0.0;
    double m_startRadius = 1.0;
    double m_lastAngleDeg = 0.0;
    double m_lastScale = 1.0;

    std::vector<std::pair<std::shared_ptr<Core::Shape>, std::shared_ptr<Core::Shape>>> m_snapshots;
};
