#include "UI/States/SelectState.h"
#include "Core/Matrix3x3.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
constexpr double kHandleHitRadiusPx = 8.0;
constexpr double kRotateStemPx = 28.0;
constexpr double kMinScaleFactor = 0.05;
} // namespace

void SelectState::onEnter(CadCanvasView* view)
{
    m_dragMode = DragMode::None;
    m_activeHandle = HandleKind::None;
    m_snapshots.clear();
    m_didModify = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::ArrowCursor);
        view->emitStatusMessage("SELECT: Click or drag box to select. Drag shape to move, corners to scale, top handle to rotate, Del to delete.");
    }
}

void SelectState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void SelectState::onMousePress(CadCanvasView* view,
                               const QPointF& scenePos,
                               Qt::MouseButton button,
                               Qt::KeyboardModifiers modifiers)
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

    m_dragStartScene = scenePos;
    m_currentScene = scenePos;
    m_didModify = false;

    // 1. Check transform handles on current selection first
    if (view->hasSelection())
    {
        const HandleKind handle = hitTestHandle(view, scenePos);
        if (handle != HandleKind::None)
        {
            m_activeHandle = handle;
            m_initialBounds = view->selectionBoundingRect();
            captureSelectionSnapshots(view);

            if (handle == HandleKind::Rotate)
            {
                m_dragMode = DragMode::Rotate;
                m_pivot = m_initialBounds.center();
                m_startAngleDeg = std::atan2(scenePos.y() - m_pivot.y(), scenePos.x() - m_pivot.x()) * kRadToDeg;
                m_lastAngleDeltaDeg = 0.0;
                view->setCursor(Qt::ClosedHandCursor);
            }
            else
            {
                m_dragMode = DragMode::Scale;
                m_pivot = oppositeCorner(m_initialBounds, handle);
                m_lastScaleX = 1.0;
                m_lastScaleY = 1.0;
            }
            view->invalidateOverlay();
            return;
        }
    }

    // 2. Hit-test shapes
    const auto hitShape = view->hitTestShape(scenePos);
    const bool multiMod = (modifiers & (Qt::ControlModifier | Qt::ShiftModifier)) != 0;

    if (hitShape != nullptr)
    {
        if (multiMod)
        {
            view->toggleShapeSelection(hitShape->id());
            return;
        }

        if (!view->isShapeSelected(hitShape->id()))
        {
            view->selectShape(hitShape->id(), false);
        }

        // Start Move drag on selection
        m_dragMode = DragMode::Move;
        m_initialBounds = view->selectionBoundingRect();
        captureSelectionSnapshots(view);
        view->setCursor(Qt::SizeAllCursor);
        view->invalidateOverlay();
        return;
    }

    // 3. Clicked empty canvas -> start marquee selection box
    if (!multiMod)
    {
        view->clearSelection();
    }
    m_dragMode = DragMode::Marquee;
    view->invalidateOverlay();
}

void SelectState::onMouseMove(CadCanvasView* view,
                              const QPointF& scenePos,
                              Qt::KeyboardModifiers modifiers)
{
    if (view == nullptr)
    {
        return;
    }

    m_currentScene = scenePos;

    if (m_dragMode == DragMode::None)
    {
        if (view->hasSelection())
        {
            const HandleKind hover = hitTestHandle(view, scenePos);
            switch (hover)
            {
            case HandleKind::TopLeft:
            case HandleKind::BottomRight:
                view->setCursor(Qt::SizeFDiagCursor);
                return;
            case HandleKind::TopRight:
            case HandleKind::BottomLeft:
                view->setCursor(Qt::SizeBDiagCursor);
                return;
            case HandleKind::Rotate:
                view->setCursor(Qt::OpenHandCursor);
                return;
            case HandleKind::None:
                break;
            }
        }
        view->setCursor(view->hitTestShape(scenePos) != nullptr ? Qt::PointingHandCursor : Qt::ArrowCursor);
        return;
    }

    if (m_dragMode == DragMode::Marquee)
    {
        view->invalidateOverlay();
        return;
    }

    if (m_dragMode == DragMode::Move)
    {
        const double dx = scenePos.x() - m_dragStartScene.x();
        const double dy = scenePos.y() - m_dragStartScene.y();
        applySnapshotTransform(view, Core::Matrix3x3::translation(dx, dy));
        m_didModify = (std::hypot(dx, dy) > 1e-6);
        return;
    }

    if (m_dragMode == DragMode::Rotate)
    {
        const double currentAngleDeg =
            std::atan2(scenePos.y() - m_pivot.y(), scenePos.x() - m_pivot.x()) * kRadToDeg;
        double deltaDeg = currentAngleDeg - m_startAngleDeg;
        if (modifiers & Qt::ShiftModifier)
        {
            deltaDeg = std::round(deltaDeg / 15.0) * 15.0;
        }
        m_lastAngleDeltaDeg = deltaDeg;
        applySnapshotTransform(view, Core::Matrix3x3::rotationAround(m_pivot, deltaDeg));
        m_didModify = (std::abs(deltaDeg) > 1e-6);
        return;
    }

    if (m_dragMode == DragMode::Scale)
    {
        const QPointF origVec = m_dragStartScene - m_pivot;
        const QPointF currVec = scenePos - m_pivot;

        double sx = 1.0;
        double sy = 1.0;
        if (std::abs(origVec.x()) > 1e-4)
        {
            sx = currVec.x() / origVec.x();
        }
        if (std::abs(origVec.y()) > 1e-4)
        {
            sy = currVec.y() / origVec.y();
        }

        // Clamp away from zero so scaling never collapses geometry to singular state
        if (std::abs(sx) < kMinScaleFactor)
        {
            sx = sx < 0.0 ? -kMinScaleFactor : kMinScaleFactor;
        }
        if (std::abs(sy) < kMinScaleFactor)
        {
            sy = sy < 0.0 ? -kMinScaleFactor : kMinScaleFactor;
        }

        if (modifiers & Qt::ShiftModifier)
        {
            const double uniform = (std::abs(sx) > std::abs(sy)) ? std::abs(sx) : std::abs(sy);
            sx = sx < 0.0 ? -uniform : uniform;
            sy = sy < 0.0 ? -uniform : uniform;
        }

        m_lastScaleX = sx;
        m_lastScaleY = sy;
        applySnapshotTransform(view, Core::Matrix3x3::scalingAround(m_pivot, sx, sy));
        m_didModify = (std::abs(sx - 1.0) > 1e-4 || std::abs(sy - 1.0) > 1e-4);
    }
}

void SelectState::onMouseRelease(CadCanvasView* view,
                                 const QPointF& scenePos,
                                 Qt::MouseButton button,
                                 Qt::KeyboardModifiers modifiers)
{
    if (view == nullptr || button != Qt::LeftButton || m_dragMode == DragMode::None)
    {
        return;
    }

    if (m_dragMode == DragMode::Marquee)
    {
        const QRectF marqueeRect = QRectF(m_dragStartScene, scenePos).normalized();
        if (marqueeRect.width() > 1e-3 || marqueeRect.height() > 1e-3)
        {
            const auto hits = view->shapesInRect(marqueeRect);
            QStringList ids = (modifiers & (Qt::ControlModifier | Qt::ShiftModifier))
                                  ? view->selectedShapeIds()
                                  : QStringList();
            for (const auto& shape : hits)
            {
                if (shape != nullptr && !ids.contains(shape->id()))
                {
                    ids.append(shape->id());
                }
            }
            view->setSelectedShapeIds(ids);
        }
    }
    else if (m_didModify)
    {
        QString label = "Transform";
        if (m_dragMode == DragMode::Move)
        {
            label = "Move";
        }
        else if (m_dragMode == DragMode::Rotate)
        {
            label = "Rotate";
        }
        else if (m_dragMode == DragMode::Scale)
        {
            label = "Scale";
        }
        view->recordInteractiveTransform(m_snapshots, label);
    }

    m_dragMode = DragMode::None;
    m_activeHandle = HandleKind::None;
    m_snapshots.clear();
    m_didModify = false;
    view->setCursor(Qt::ArrowCursor);
    view->invalidateOverlay();
}

void SelectState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr)
    {
        return;
    }

    // 1. Marquee selection box
    if (m_dragMode == DragMode::Marquee)
    {
        painter->save();
        const QRectF rect = QRectF(m_dragStartScene, m_currentScene).normalized();
        QPen pen(QColor("#4DA6FF"));
        pen.setWidthF(1.0);
        pen.setStyle(Qt::DashLine);
        pen.setCosmetic(true);
        painter->setPen(pen);
        painter->setBrush(QColor(77, 166, 255, 40));
        painter->drawRect(rect);
        painter->restore();
        return;
    }

    // 2. Selection bounding box & control handles
    if (!view->hasSelection())
    {
        return;
    }

    const QRectF bounds = view->selectionBoundingRect();
    if (bounds.isNull())
    {
        return;
    }

    painter->save();

    // Dashed outer selection box in scene coordinates
    QPen boxPen(QColor("#4DA6FF"));
    boxPen.setWidthF(1.2);
    boxPen.setStyle(Qt::DashLine);
    boxPen.setCosmetic(true);
    painter->setPen(boxPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(bounds);

    // Draw rotate guide line if actively rotating
    if (m_dragMode == DragMode::Rotate)
    {
        QPen guidePen(QColor("#FFB84D"));
        guidePen.setWidthF(1.0);
        guidePen.setStyle(Qt::DotLine);
        guidePen.setCosmetic(true);
        painter->setPen(guidePen);
        painter->drawLine(m_pivot, m_currentScene);
    }

    // Draw screen-space handles so they stay crisp at any zoom level
    const QPoint tl = view->mapFromScene(bounds.topLeft());
    const QPoint tr = view->mapFromScene(bounds.topRight());
    const QPoint br = view->mapFromScene(bounds.bottomRight());
    const QPoint bl = view->mapFromScene(bounds.bottomLeft());
    const QPoint topMid((tl.x() + tr.x()) / 2, std::min(tl.y(), tr.y()));
    const QPoint rotHandle(topMid.x(), topMid.y() - static_cast<int>(kRotateStemPx));

    painter->resetTransform();

    // Stem connecting top-center to rotate handle
    painter->setPen(QPen(QColor("#4DA6FF"), 1.2));
    painter->drawLine(topMid, rotHandle);

    // 4 Corner scale handles (squares)
    painter->setPen(QPen(QColor("#1E2832"), 1.2));
    painter->setBrush(QColor("#FFFFFF"));
    const QPoint corners[4] = { tl, tr, br, bl };
    for (const QPoint& c : corners)
    {
        painter->drawRect(QRect(c.x() - 4, c.y() - 4, 8, 8));
    }

    // Rotate handle (amber circle)
    painter->setBrush(QColor("#FFB84D"));
    painter->drawEllipse(rotHandle, 5, 5);

    // Live HUD badge while dragging Move / Rotate / Scale
    if (m_dragMode == DragMode::Move || m_dragMode == DragMode::Rotate || m_dragMode == DragMode::Scale)
    {
        QString hudText;
        if (m_dragMode == DragMode::Move)
        {
            const QPointF d = m_currentScene - m_dragStartScene;
            hudText = QString("dX: %1  dY: %2").arg(d.x(), 0, 'f', 2).arg(d.y(), 0, 'f', 2);
        }
        else if (m_dragMode == DragMode::Rotate)
        {
            hudText = QString("Angle: %1 deg").arg(m_lastAngleDeltaDeg, 0, 'f', 1);
        }
        else if (m_dragMode == DragMode::Scale)
        {
            hudText = QString("Scale: %1 x %2").arg(m_lastScaleX, 0, 'f', 2).arg(m_lastScaleY, 0, 'f', 2);
        }

        const QPoint screenPos = view->mapFromScene(m_currentScene) + QPoint(14, -14);
        const QFontMetrics fm(painter->font());
        const QRect badge = fm.boundingRect(hudText).adjusted(-6, -3, 6, 3).translated(screenPos);
        painter->fillRect(badge, QColor(25, 32, 40, 220));
        painter->setPen(QColor("#FFFFFF"));
        painter->drawText(badge, Qt::AlignCenter, hudText);
    }

    painter->restore();
}

void SelectState::cancel(CadCanvasView* view)
{
    if (m_dragMode == DragMode::Move || m_dragMode == DragMode::Rotate || m_dragMode == DragMode::Scale)
    {
        restoreSelectionSnapshots(view);
    }
    m_dragMode = DragMode::None;
    m_activeHandle = HandleKind::None;
    m_snapshots.clear();
    m_didModify = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::ArrowCursor);
        view->invalidateOverlay();
    }
}

SelectState::HandleKind SelectState::hitTestHandle(const CadCanvasView* view, const QPointF& scenePos) const
{
    if (view == nullptr || !view->hasSelection())
    {
        return HandleKind::None;
    }

    const QRectF bounds = view->selectionBoundingRect();
    if (bounds.isNull())
    {
        return HandleKind::None;
    }

    const QPoint cursorPx = view->mapFromScene(scenePos);
    const HandleKind kinds[] = {
        HandleKind::Rotate,
        HandleKind::TopLeft,
        HandleKind::TopRight,
        HandleKind::BottomRight,
        HandleKind::BottomLeft
    };

    for (HandleKind kind : kinds)
    {
        const QPoint handlePx = view->mapFromScene(handleScenePosition(view, bounds, kind));
        const double distPx = std::hypot(cursorPx.x() - handlePx.x(), cursorPx.y() - handlePx.y());
        if (distPx <= kHandleHitRadiusPx)
        {
            return kind;
        }
    }
    return HandleKind::None;
}

QPointF SelectState::handleScenePosition(const CadCanvasView* view,
                                         const QRectF& bounds,
                                         HandleKind kind) const
{
    switch (kind)
    {
    case HandleKind::TopLeft:
        return bounds.topLeft();
    case HandleKind::TopRight:
        return bounds.topRight();
    case HandleKind::BottomRight:
        return bounds.bottomRight();
    case HandleKind::BottomLeft:
        return bounds.bottomLeft();
    case HandleKind::Rotate:
    {
        const QPoint tl = view->mapFromScene(bounds.topLeft());
        const QPoint tr = view->mapFromScene(bounds.topRight());
        const QPoint rotPx((tl.x() + tr.x()) / 2, std::min(tl.y(), tr.y()) - static_cast<int>(kRotateStemPx));
        return view->mapToScene(rotPx);
    }
    case HandleKind::None:
        break;
    }
    return QPointF();
}

QPointF SelectState::oppositeCorner(const QRectF& bounds, HandleKind kind) const
{
    switch (kind)
    {
    case HandleKind::TopLeft:
        return bounds.bottomRight();
    case HandleKind::TopRight:
        return bounds.bottomLeft();
    case HandleKind::BottomRight:
        return bounds.topLeft();
    case HandleKind::BottomLeft:
        return bounds.topRight();
    default:
        return bounds.center();
    }
}

void SelectState::captureSelectionSnapshots(const CadCanvasView* view)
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

void SelectState::restoreSelectionSnapshots(CadCanvasView* view)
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

void SelectState::applySnapshotTransform(CadCanvasView* view, const Core::Matrix3x3& matrix)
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
