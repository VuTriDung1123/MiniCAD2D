#include "Core/Line.h"

#include <cmath>

namespace Core
{

Line::Line(const QPointF& start, const QPointF& end)
    : m_start(start)
    , m_end(end)
{
}

double Line::length() const
{
    return std::hypot(m_end.x() - m_start.x(), m_end.y() - m_start.y());
}

void Line::draw(QPainter* painter) const
{
    if (painter == nullptr)
    {
        return;
    }
    painter->save();
    painter->setPen(m_style.toPen());
    painter->setBrush(Qt::NoBrush);
    painter->drawLine(m_start, m_end);
    painter->restore();
}

QRectF Line::boundingRect() const
{
    return QRectF(m_start, m_end).normalized();
}

bool Line::contains(const QPointF& point, double tolerance) const
{
    return distanceToSegment(point, m_start, m_end) <= tolerance;
}

void Line::transform(const Matrix3x3& matrix)
{
    if (!matrix.isFinite())
    {
        return;
    }
    m_start = matrix.map(m_start);
    m_end = matrix.map(m_end);
}

QPointF Line::center() const
{
    return (m_start + m_end) * 0.5;
}

std::vector<QPointF> Line::controlPoints() const
{
    return { m_start, m_end };
}

std::shared_ptr<Shape> Line::clone() const
{
    auto copy = std::make_shared<Line>(m_start, m_end);
    copyBasePropertiesTo(*copy);
    return copy;
}

bool Line::copyGeometryFrom(const Shape& other)
{
    if (other.type() != ShapeType::Line)
    {
        return false;
    }
    const auto& src = static_cast<const Line&>(other);
    m_start = src.m_start;
    m_end = src.m_end;
    return true;
}

QJsonObject Line::toJson() const
{
    QJsonObject geom;
    geom["x1"] = m_start.x();
    geom["y1"] = m_start.y();
    geom["x2"] = m_end.x();
    geom["y2"] = m_end.y();
    return buildBaseJson(geom);
}

} // namespace Core
