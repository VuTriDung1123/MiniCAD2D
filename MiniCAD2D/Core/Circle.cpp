#include "Core/Circle.h"

#include <algorithm>
#include <cmath>

namespace Core
{

Circle::Circle(const QPointF& center, double radius)
    : m_center(center)
    , m_radius(std::isfinite(radius) ? std::max(0.0, radius) : 0.0)
{
}

void Circle::setRadius(double radius)
{
    if (std::isfinite(radius))
    {
        m_radius = std::max(0.0, radius);
    }
}

void Circle::draw(QPainter* painter) const
{
    if (painter == nullptr)
    {
        return;
    }
    painter->save();
    painter->setPen(m_style.toPen());
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(m_center, m_radius, m_radius);
    painter->restore();
}

QRectF Circle::boundingRect() const
{
    return QRectF(m_center.x() - m_radius,
                  m_center.y() - m_radius,
                  m_radius * 2.0,
                  m_radius * 2.0);
}

bool Circle::contains(const QPointF& point, double tolerance) const
{
    const double dist = std::hypot(point.x() - m_center.x(), point.y() - m_center.y());
    return std::abs(dist - m_radius) <= tolerance;
}

void Circle::transform(const Matrix3x3& matrix)
{
    if (!matrix.isFinite())
    {
        return;
    }
    const QPointF newCenter = matrix.map(m_center);
    const QPointF rxPt = matrix.map(QPointF(m_center.x() + m_radius, m_center.y()));
    const QPointF ryPt = matrix.map(QPointF(m_center.x(), m_center.y() + m_radius));

    const double rx = std::hypot(rxPt.x() - newCenter.x(), rxPt.y() - newCenter.y());
    const double ry = std::hypot(ryPt.x() - newCenter.x(), ryPt.y() - newCenter.y());

    m_center = newCenter;
    m_radius = std::max(0.0, (rx + ry) * 0.5);
}

std::vector<QPointF> Circle::controlPoints() const
{
    return {
        QPointF(m_center.x() + m_radius, m_center.y()),
        QPointF(m_center.x() - m_radius, m_center.y()),
        QPointF(m_center.x(), m_center.y() + m_radius),
        QPointF(m_center.x(), m_center.y() - m_radius)
    };
}

std::shared_ptr<Shape> Circle::clone() const
{
    auto copy = std::make_shared<Circle>(m_center, m_radius);
    copyBasePropertiesTo(*copy);
    return copy;
}

bool Circle::copyGeometryFrom(const Shape& other)
{
    if (other.type() != ShapeType::Circle)
    {
        return false;
    }
    const auto& src = static_cast<const Circle&>(other);
    m_center = src.m_center;
    m_radius = src.m_radius;
    return true;
}

QJsonObject Circle::toJson() const
{
    QJsonObject geom;
    geom["cx"] = m_center.x();
    geom["cy"] = m_center.y();
    geom["radius"] = m_radius;
    return buildBaseJson(geom);
}

} // namespace Core
