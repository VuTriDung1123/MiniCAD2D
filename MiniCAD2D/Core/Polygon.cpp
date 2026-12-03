#include "Core/Polygon.h"

#include <QJsonArray>
#include <algorithm>

namespace Core
{

Polygon::Polygon(const std::vector<QPointF>& points, bool closed)
    : m_points(points)
    , m_closed(closed)
{
}

void Polygon::draw(QPainter* painter) const
{
    if (painter == nullptr || m_points.size() < 2)
    {
        return;
    }
    painter->save();
    painter->setPen(m_style.toPen());
    painter->setBrush(Qt::NoBrush);
    if (m_closed && m_points.size() >= 3)
    {
        painter->drawPolygon(m_points.data(), static_cast<int>(m_points.size()));
    }
    else
    {
        painter->drawPolyline(m_points.data(), static_cast<int>(m_points.size()));
    }
    painter->restore();
}

QRectF Polygon::boundingRect() const
{
    if (m_points.empty())
    {
        return QRectF();
    }

    double minX = m_points[0].x();
    double maxX = m_points[0].x();
    double minY = m_points[0].y();
    double maxY = m_points[0].y();

    for (size_t i = 1; i < m_points.size(); ++i)
    {
        minX = std::min(minX, m_points[i].x());
        maxX = std::max(maxX, m_points[i].x());
        minY = std::min(minY, m_points[i].y());
        maxY = std::max(maxY, m_points[i].y());
    }
    return QRectF(QPointF(minX, minY), QPointF(maxX, maxY));
}

bool Polygon::contains(const QPointF& point, double tolerance) const
{
    if (m_points.size() < 2)
    {
        return false;
    }

    const size_t edgeCount = m_closed ? m_points.size() : (m_points.size() - 1);
    for (size_t i = 0; i < edgeCount; ++i)
    {
        const QPointF& a = m_points[i];
        const QPointF& b = m_points[(i + 1) % m_points.size()];
        if (distanceToSegment(point, a, b) <= tolerance)
        {
            return true;
        }
    }
    return false;
}

void Polygon::transform(const Matrix3x3& matrix)
{
    if (!matrix.isFinite())
    {
        return;
    }
    for (QPointF& pt : m_points)
    {
        pt = matrix.map(pt);
    }
}

QPointF Polygon::center() const
{
    if (m_points.empty())
    {
        return QPointF(0.0, 0.0);
    }
    double sumX = 0.0;
    double sumY = 0.0;
    for (const QPointF& pt : m_points)
    {
        sumX += pt.x();
        sumY += pt.y();
    }
    const double invN = 1.0 / static_cast<double>(m_points.size());
    return QPointF(sumX * invN, sumY * invN);
}

std::shared_ptr<Shape> Polygon::clone() const
{
    auto copy = std::make_shared<Polygon>(m_points, m_closed);
    copyBasePropertiesTo(*copy);
    return copy;
}

bool Polygon::copyGeometryFrom(const Shape& other)
{
    if (other.type() != ShapeType::Polygon)
    {
        return false;
    }
    const auto& src = static_cast<const Polygon&>(other);
    m_points = src.m_points;
    m_closed = src.m_closed;
    return true;
}

QJsonObject Polygon::toJson() const
{
    QJsonArray ptsArray;
    for (const QPointF& pt : m_points)
    {
        QJsonObject p;
        p["x"] = pt.x();
        p["y"] = pt.y();
        ptsArray.append(p);
    }

    QJsonObject geom;
    geom["points"] = ptsArray;
    geom["closed"] = m_closed;
    return buildBaseJson(geom);
}

} // namespace Core
