#include "UI/States/DrawCircleState.h"
#include "Core/Circle.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <cmath>
#include <memory>

void DrawCircleState::onEnter(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::CrossCursor);
        view->emitStatusMessage("CIRCLE: Click center and drag (or click edge) to set radius. Right-click/Esc to cancel.");
    }
}

void DrawCircleState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void DrawCircleState::onMousePress(CadCanvasView* view,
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
        m_center = scenePos;
        m_currentPoint = scenePos;
        view->invalidateOverlay();
    }
    else
    {
        finishCircle(view, scenePos);
    }
}

void DrawCircleState::onMouseMove(CadCanvasView* view,
                                  const QPointF& scenePos,
                                  Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr || !m_isDrawing)
    {
        return;
    }

    m_currentPoint = scenePos;
    const double dragThreshold = 4.0 / std::max(view->currentZoom(), 1e-6);
    if (std::hypot(m_currentPoint.x() - m_center.x(),
                   m_currentPoint.y() - m_center.y()) >= dragThreshold)
    {
        m_dragged = true;
    }
    view->invalidateOverlay();
}

void DrawCircleState::onMouseRelease(CadCanvasView* view,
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
        finishCircle(view, scenePos);
    }
}

void DrawCircleState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr || !m_isDrawing)
    {
        return;
    }

    const double radius = std::hypot(m_currentPoint.x() - m_center.x(),
                                     m_currentPoint.y() - m_center.y());

    painter->save();
    QPen previewPen(QColor("#4DA6FF"));
    previewPen.setWidthF(1.5);
    previewPen.setStyle(Qt::DashLine);
    previewPen.setCosmetic(true);
    painter->setPen(previewPen);
    painter->setBrush(QColor(77, 166, 255, 20));
    painter->drawEllipse(m_center, radius, radius);

    // Radius guide line
    QPen guidePen(QColor("#8EC5FF"));
    guidePen.setWidthF(1.0);
    guidePen.setStyle(Qt::DotLine);
    guidePen.setCosmetic(true);
    painter->setPen(guidePen);
    painter->drawLine(m_center, m_currentPoint);

    // Live radius HUD badge
    const QPoint screenPos = view->mapFromScene(m_currentPoint) + QPoint(14, -14);
    painter->resetTransform();
    const QString text = QString("R: %1").arg(radius, 0, 'f', 2);
    const QFontMetrics fm(painter->font());
    const QRect badge = fm.boundingRect(text).adjusted(-6, -3, 6, 3).translated(screenPos);
    painter->fillRect(badge, QColor(25, 32, 40, 210));
    painter->setPen(QColor("#D3D8DE"));
    painter->drawText(badge, Qt::AlignCenter, text);
    painter->restore();
}

void DrawCircleState::cancel(CadCanvasView* view)
{
    m_isDrawing = false;
    m_dragged = false;
    if (view != nullptr)
    {
        view->invalidateOverlay();
    }
}

void DrawCircleState::finishCircle(CadCanvasView* view, const QPointF& edgePos)
{
    const double radius = std::hypot(edgePos.x() - m_center.x(),
                                     edgePos.y() - m_center.y());
    if (radius > 1e-3)
    {
        auto circle = std::make_shared<Core::Circle>(m_center, radius);
        circle->setStyle(view->activeStyle());
        view->commitNewShape(circle);
    }

    m_isDrawing = false;
    m_dragged = false;
    view->invalidateOverlay();
}
