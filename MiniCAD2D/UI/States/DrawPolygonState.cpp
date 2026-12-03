#include "UI/States/DrawPolygonState.h"
#include "Core/Polygon.h"
#include "UI/CadCanvasView.h"

#include <QPainter>
#include <QPen>
#include <cmath>
#include <memory>

void DrawPolygonState::onEnter(CadCanvasView* view)
{
    m_vertices.clear();
    m_hasCursor = false;
    if (view != nullptr)
    {
        view->setCursor(Qt::CrossCursor);
        view->emitStatusMessage("POLYGON: Click vertices, double-click/right-click/Enter (or click start) to close. Esc to cancel.");
    }
}

void DrawPolygonState::onExit(CadCanvasView* view)
{
    cancel(view);
}

void DrawPolygonState::onMousePress(CadCanvasView* view,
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
        finishPolygon(view);
        return;
    }

    if (button != Qt::LeftButton)
    {
        return;
    }

    // Close polygon if user clicks near the first vertex with >= 3 vertices
    if (m_vertices.size() >= 3)
    {
        const double distToStart = std::hypot(scenePos.x() - m_vertices.front().x(),
                                              scenePos.y() - m_vertices.front().y());
        if (distToStart <= view->pickToleranceInScene())
        {
            finishPolygon(view);
            return;
        }
    }

    // Avoid pushing duplicate consecutive vertex (e.g. first click of a double-click)
    if (!m_vertices.empty())
    {
        const double distToLast = std::hypot(scenePos.x() - m_vertices.back().x(),
                                             scenePos.y() - m_vertices.back().y());
        if (distToLast <= 1e-3)
        {
            return;
        }
    }

    m_vertices.push_back(scenePos);
    m_currentPoint = scenePos;
    m_hasCursor = true;
    view->invalidateOverlay();
}

void DrawPolygonState::onMouseMove(CadCanvasView* view,
                                   const QPointF& scenePos,
                                   Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr || m_vertices.empty())
    {
        return;
    }
    m_currentPoint = scenePos;
    m_hasCursor = true;
    view->invalidateOverlay();
}

void DrawPolygonState::onMouseRelease(CadCanvasView* /*view*/,
                                      const QPointF& /*scenePos*/,
                                      Qt::MouseButton /*button*/,
                                      Qt::KeyboardModifiers /*modifiers*/)
{
}

void DrawPolygonState::onMouseDoubleClick(CadCanvasView* view,
                                          const QPointF& /*scenePos*/,
                                          Qt::MouseButton button)
{
    if (view == nullptr || button != Qt::LeftButton)
    {
        return;
    }
    finishPolygon(view);
}

void DrawPolygonState::onKeyPress(CadCanvasView* view,
                                  int key,
                                  Qt::KeyboardModifiers /*modifiers*/)
{
    if (view == nullptr)
    {
        return;
    }
    if (key == Qt::Key_Return || key == Qt::Key_Enter)
    {
        finishPolygon(view);
    }
}

void DrawPolygonState::paintOverlay(QPainter* painter, const CadCanvasView* view) const
{
    if (painter == nullptr || view == nullptr || m_vertices.empty())
    {
        return;
    }

    painter->save();
    QPen edgePen(QColor("#4DA6FF"));
    edgePen.setWidthF(1.5);
    edgePen.setStyle(Qt::DashLine);
    edgePen.setCosmetic(true);
    painter->setPen(edgePen);

    for (size_t i = 1; i < m_vertices.size(); ++i)
    {
        painter->drawLine(m_vertices[i - 1], m_vertices[i]);
    }

    if (m_hasCursor)
    {
        painter->drawLine(m_vertices.back(), m_currentPoint);

        if (m_vertices.size() >= 2)
        {
            QPen closePen(QColor("#8EC5FF"));
            closePen.setWidthF(1.0);
            closePen.setStyle(Qt::DotLine);
            closePen.setCosmetic(true);
            painter->setPen(closePen);
            painter->drawLine(m_currentPoint, m_vertices.front());
        }
    }

    // Draw vertex markers in screen space
    painter->resetTransform();
    painter->setPen(QPen(QColor("#FFFFFF"), 1.0));
    painter->setBrush(QColor("#4DA6FF"));
    for (size_t i = 0; i < m_vertices.size(); ++i)
    {
        const QPoint pt = view->mapFromScene(m_vertices[i]);
        const int r = (i == 0 && m_vertices.size() >= 3) ? 5 : 3;
        painter->drawEllipse(pt, r, r);
    }

    if (m_hasCursor)
    {
        const QPoint screenPos = view->mapFromScene(m_currentPoint) + QPoint(14, -14);
        const QString text = QString("Vertices: %1").arg(m_vertices.size());
        const QFontMetrics fm(painter->font());
        const QRect badge = fm.boundingRect(text).adjusted(-6, -3, 6, 3).translated(screenPos);
        painter->fillRect(badge, QColor(25, 32, 40, 210));
        painter->setPen(QColor("#D3D8DE"));
        painter->drawText(badge, Qt::AlignCenter, text);
    }

    painter->restore();
}

void DrawPolygonState::cancel(CadCanvasView* view)
{
    m_vertices.clear();
    m_hasCursor = false;
    if (view != nullptr)
    {
        view->invalidateOverlay();
    }
}

void DrawPolygonState::finishPolygon(CadCanvasView* view)
{
    if (m_vertices.size() >= 3)
    {
        auto polygon = std::make_shared<Core::Polygon>(m_vertices, true);
        polygon->setStyle(view->activeStyle());
        view->commitNewShape(polygon);
    }
    else if (!m_vertices.empty())
    {
        view->emitStatusMessage("POLYGON cancelled: at least 3 vertices required.");
    }

    m_vertices.clear();
    m_hasCursor = false;
    view->invalidateOverlay();
}
