#include "UI/States/DrawLineState.h"
#include "Core/Line.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <cmath>
#include <memory>

void DrawLineState::onEnter(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::CrossCursor);
        view->emitStatusMessage("LINE: Click and drag (or click 2 points) to draw a line. Right-click/Esc to cancel.");
    }
}

void DrawLineState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void DrawLineState::onMousePress(CadCanvasView* view,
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
        finishLine(view, scenePos);
    }
}

void DrawLineState::onMouseMove(CadCanvasView* view,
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

void DrawLineState::onMouseRelease(CadCanvasView* view,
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
        finishLine(view, scenePos);
    }
}

void DrawLineState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr || !m_isDrawing)
    {
        return;
    }

    painter->save();
    QPen previewPen(QColor("#4DA6FF"));
    previewPen.setWidthF(1.5);
    previewPen.setStyle(Qt::DashLine);
    previewPen.setCosmetic(true);
    painter->setPen(previewPen);
    painter->drawLine(m_startPoint, m_currentPoint);

    // Draw HUD badge with live length in screen coordinates
    const double length = std::hypot(m_currentPoint.x() - m_startPoint.x(),
                                     m_currentPoint.y() - m_startPoint.y());
    const QPoint screenPos = view->mapFromScene(m_currentPoint) + QPoint(14, -14);
    painter->resetTransform();
    const QString text = QString("L: %1").arg(length, 0, 'f', 2);
    const QFontMetrics fm(painter->font());
    const QRect badge = fm.boundingRect(text).adjusted(-6, -3, 6, 3).translated(screenPos);
    painter->fillRect(badge, QColor(25, 32, 40, 210));
    painter->setPen(QColor("#D3D8DE"));
    painter->drawText(badge, Qt::AlignCenter, text);
    painter->restore();
}

void DrawLineState::cancel(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->invalidateOverlay();
    }
}

void DrawLineState::finishLine(CadCanvasView* view, const QPointF& endPos)
{
    const double length = std::hypot(endPos.x() - m_startPoint.x(),
                                     endPos.y() - m_startPoint.y());
    if (length > 1e-3)
    {
        auto line = std::make_shared<Core::Line>(m_startPoint, endPos);
        line->setStyle(view->activeStyle());
        view->commitNewShape(line);
    }

    m_isDrawing = false;
    m_dragged = false;
    view->invalidateOverlay();
}
