#include "UI/States/TransformState.h"
#include "Core/Matrix3x3.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
constexpr double kMinScale = 0.05;
} // namespace

TransformState::TransformState(ToolMode mode)
    : m_mode(mode)
{
}

void TransformState::onEnter(CadCanvasView* view)
{
    m_isDragging = false;
    m_didModify = false;
    m_snapshots.clear();

    if (view == nullptr)
    {
        return;
    }

    switch (m_mode)
    {
    case ToolMode::Move:
        view->setCursor(Qt::SizeAllCursor);
        view->emitStatusMessage("MOVE: Click & drag selected shape(s), or type 'MOVE dx dy'.");
        break;
    case ToolMode::Rotate:
        view->setCursor(Qt::OpenHandCursor);
        view->emitStatusMessage("ROTATE: Drag around center (Shift = 15 deg snap), or type 'ROTATE angle'.");
        break;
    case ToolMode::Scale:
        view->setCursor(Qt::SizeFDiagCursor);
        view->emitStatusMessage("SCALE: Drag inward/outward from center, or type 'SCALE sx [sy]'.");
        break;
    default:
        break;
    }
}

void TransformState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void TransformState::onMousePress(CadCanvasView* view,
                                  const QPointF& scenePos,
                                  Qt::MouseButton button,
                                  Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr)
    {
        return;
    }

    if (button == Qt::RightButton)
    {
        cancel(view);
        return;
    }

    if (button != Qt::LeftButton)
    {
        return;
    }

    // If nothing selected yet, allow clicking a shape directly to select and begin transforming
    if (!view->hasSelection())
    {
        auto hit = view->hitTestShape(scenePos);
        if (hit == nullptr)
        {
            view->emitStatusMessage("Select at least one shape first.");
            return;
        }
        view->selectShape(hit->id(), false);
    }

    m_isDragging = true;
    m_didModify = false;
    m_dragStartScene = scenePos;
    m_currentScene = scenePos;
    m_pivot = view->selectionBoundingRect().center();
    m_startAngleDeg = std::atan2(scenePos.y() - m_pivot.y(), scenePos.x() - m_pivot.x()) * kRadToDeg;
    m_startRadius = std::max(1.0, std::hypot(scenePos.x() - m_pivot.x(), scenePos.y() - m_pivot.y()));
    m_lastAngleDeg = 0.0;
    m_lastScale = 1.0;

    captureSelectionSnapshots(view);
    view->invalidateOverlay();
}

void TransformState::onMouseMove(CadCanvasView* view,
                                 const QPointF& scenePos,
                                 Qt::KeyboardModifiers modifiers)
{
    if (view == nullptr || !m_isDragging)
    {
        return;
    }

    m_currentScene = scenePos;

    if (m_mode == ToolMode::Move)
    {
        const double dx = scenePos.x() - m_dragStartScene.x();
        const double dy = scenePos.y() - m_dragStartScene.y();
        applySnapshotTransform(view, Core::Matrix3x3::translation(dx, dy));
        m_didModify = (std::hypot(dx, dy) > 1e-6);
    }
    else if (m_mode == ToolMode::Rotate)
    {
        const double currentAngleDeg =
            std::atan2(scenePos.y() - m_pivot.y(), scenePos.x() - m_pivot.x()) * kRadToDeg;
        double delta = currentAngleDeg - m_startAngleDeg;
        if (modifiers & Qt::ShiftModifier)
        {
            delta = std::round(delta / 15.0) * 15.0;
        }
        m_lastAngleDeg = delta;
        applySnapshotTransform(view, Core::Matrix3x3::rotationAround(m_pivot, delta));
        m_didModify = (std::abs(delta) > 1e-6);
    }
    else if (m_mode == ToolMode::Scale)
    {
        const double currRadius = std::hypot(scenePos.x() - m_pivot.x(), scenePos.y() - m_pivot.y());
        const double factor = std::max(kMinScale, currRadius / m_startRadius);
        m_lastScale = factor;
        applySnapshotTransform(view, Core::Matrix3x3::scalingAround(m_pivot, factor, factor));
        m_didModify = (std::abs(factor - 1.0) > 1e-4);
    }
}

void TransformState::onMouseRelease(CadCanvasView* view,
                                    const QPointF& /*scenePos*/,
                                    Qt::MouseButton button,
                                    Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr || !m_isDragging || button != Qt::LeftButton)
    {
        return;
    }

    if (m_didModify)
    {
        view->recordInteractiveTransform(m_snapshots, toolModeToString(m_mode));
    }

    m_isDragging = false;
    m_didModify = false;
    m_snapshots.clear();
    view->invalidateOverlay();
}

void TransformState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr || !view->hasSelection())
    {
        return;
    }

    painter->save();
    const QRectF bounds = view->selectionBoundingRect();
    QPen boxPen(QColor("#FFB84D"));
    boxPen.setWidthF(1.2);
    boxPen.setStyle(Qt::DashLine);
    boxPen.setCosmetic(true);
    painter->setPen(boxPen);
    painter->drawRect(bounds);

    if (m_isDragging)
    {
        QPen guidePen(QColor("#FFB84D"));
        guidePen.setWidthF(1.0);
        guidePen.setStyle(Qt::DotLine);
        guidePen.setCosmetic(true);
        painter->setPen(guidePen);
        painter->drawLine(m_mode == ToolMode::Move ? m_dragStartScene : m_pivot, m_currentScene);

        QString hudText;
        if (m_mode == ToolMode::Move)
        {
            const QPointF d = m_currentScene - m_dragStartScene;
            hudText = QString("Move: (%1, %2)").arg(d.x(), 0, 'f', 2).arg(d.y(), 0, 'f', 2);
        }
        else if (m_mode == ToolMode::Rotate)
        {
            hudText = QString("Rotate: %1 deg").arg(m_lastAngleDeg, 0, 'f', 1);
        }
        else if (m_mode == ToolMode::Scale)
        {
            hudText = QString("Scale: %1x").arg(m_lastScale, 0, 'f', 2);
        }

        const QPoint screenPos = view->mapFromScene(m_currentScene) + QPoint(14, -14);
        painter->resetTransform();
        const QFontMetrics fm(painter->font());
        const QRect badge = fm.boundingRect(hudText).adjusted(-6, -3, 6, 3).translated(screenPos);
        painter->fillRect(badge, QColor(25, 32, 40, 220));
        painter->setPen(QColor("#FFFFFF"));
        painter->drawText(badge, Qt::AlignCenter, hudText);
    }

    painter->restore();
}

void TransformState::cancel(CadCanvasView* view)
{
    if (m_isDragging)
    {
        restoreSelectionSnapshots(view);
    }
    m_isDragging = false;
    m_didModify = false;
    m_snapshots.clear();
    if (view != nullptr)
    {
        view->invalidateOverlay();
    }
}

void TransformState::captureSelectionSnapshots(const CadCanvasView* view)
{
    m_snapshots.clear();
    if (view == nullptr)
    {
        return;
    }
    for (const auto& shape : view->selectedShapes())
    {
        if (shape != nullptr)
        {
            m_snapshots.emplace_back(shape, shape->clone());
        }
    }
}

void TransformState::restoreSelectionSnapshots(CadCanvasView* view)
{
    for (const auto& pair : m_snapshots)
    {
        if (pair.first != nullptr && pair.second != nullptr)
        {
            pair.first->copyGeometryFrom(*pair.second);
        }
    }
    if (view != nullptr)
    {
        view->syncSelectedShapeItems();
    }
}

void TransformState::applySnapshotTransform(CadCanvasView* view, const Core::Matrix3x3& matrix)
{
    if (!matrix.isFinite())
    {
        return;
    }
    for (const auto& pair : m_snapshots)
    {
        if (pair.first != nullptr && pair.second != nullptr)
        {
            pair.first->copyGeometryFrom(*pair.second);
            pair.first->transform(matrix);
        }
    }
    if (view != nullptr)
    {
        view->syncSelectedShapeItems();
    }
}
