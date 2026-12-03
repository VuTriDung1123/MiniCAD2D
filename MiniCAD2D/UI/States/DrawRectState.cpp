#include "UI/States/DrawRectState.h"
#include "Core/Rectangle.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <QRectF>
#include <cmath>
#include <memory>

void DrawRectState::onEnter(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::CrossCursor);
        view->emitStatusMessage("RECTANGLE: Click and drag opposite corners (or click 2 corners). Right-click/Esc to cancel.");
    }
}

void DrawRectState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void DrawRectState::onMousePress(CadCanvasView* view,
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

    if (!m_isDrawing)
    {
        m_isDrawing = true;
        m_dragged = false;
        m_startPoint = scenePos;
        m_currentPoint = scenePos;
        view->invalidateOverlay();
    }
    else
    {
        finishRect(view, scenePos);
    }
}

void DrawRectState::onMouseMove(CadCanvasView* view,
                                const QPointF& scenePos,
                                Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr || !m_isDrawing)
    {
        return;
    }

    m_currentPoint = scenePos;
    const double dragThreshold = 4.0 / std::max(view->currentZoom(), 1e-6);
    if (std::hypot(m_currentPoint.x() - m_startPoint.x(),
                   m_currentPoint.y() - m_startPoint.y()) >= dragThreshold)
    {
        m_dragged = true;
    }
    view->invalidateOverlay();
}

void DrawRectState::onMouseRelease(CadCanvasView* view,
                                   const QPointF& scenePos,
                                   Qt::MouseButton button,
                                   Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr || !m_isDrawing || button != Qt::LeftButton)
    {
        return;
    }

    if (m_dragged)
    {
        finishRect(view, scenePos);
    }
}

void DrawRectState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr || !m_isDrawing)
    {
        return;
    }

    const QRectF previewRect = QRectF(m_startPoint, m_currentPoint).normalized();

    painter->save();
    QPen previewPen(QColor("#4DA6FF"));
    previewPen.setWidthF(1.5);
    previewPen.setStyle(Qt::DashLine);
    previewPen.setCosmetic(true);
    painter->setPen(previewPen);
    painter->setBrush(QColor(77, 166, 255, 25));
    painter->drawRect(previewRect);

    // Live dimensions HUD badge
    const QPoint screenPos = view->mapFromScene(m_currentPoint) + QPoint(14, -14);
    painter->resetTransform();
    const QString text = QString("W: %1  H: %2")
                             .arg(previewRect.width(), 0, 'f', 2)
                             .arg(previewRect.height(), 0, 'f', 2);
    const QFontMetrics fm(painter->font());
    const QRect badge = fm.boundingRect(text).adjusted(-6, -3, 6, 3).translated(screenPos);
    painter->fillRect(badge, QColor(25, 32, 40, 210));
    painter->setPen(QColor("#D3D8DE"));
    painter->drawText(badge, Qt::AlignCenter, text);
    painter->restore();
}

void DrawRectState::cancel(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->invalidateOverlay();
    }
}

void DrawRectState::finishRect(CadCanvasView* view, const QPointF& endPos)
{
    const QRectF rect = QRectF(m_startPoint, endPos).normalized();
    if (rect.width() > 1e-3 && rect.height() > 1e-3)
    {
        auto shape = std::make_shared<Core::Rectangle>(m_startPoint, endPos);
        shape->setStyle(view->activeStyle());
        view->commitNewShape(shape);
    }

    m_isDrawing = false;
    m_dragged = false;
    view->invalidateOverlay();
}
