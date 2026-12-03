#include "Core/Rectangle.h"

#include <QJsonArray>
#include <algorithm>
#include <cmath>

namespace Core
{

Rectangle::Rectangle()
    : m_corners{ QPointF(0.0, 0.0), QPointF(0.0, 0.0), QPointF(0.0, 0.0), QPointF(0.0, 0.0) }
{
}

Rectangle::Rectangle(const QPointF& p1, const QPointF& p2)
{
    setFromOppositeCorners(p1, p2);
}

Rectangle::Rectangle(const std::array<QPointF, 4>& corners)
    : m_corners(corners)
{
}

void Rectangle::setFromOppositeCorners(const QPointF& p1, const QPointF& p2)
{
    const double left = std::min(p1.x(), p2.x());
    const double right = std::max(p1.x(), p2.x());
    const double top = std::min(p1.y(), p2.y());
    const double bottom = std::max(p1.y(), p2.y());

    m_corners[0] = QPointF(left, top);
    m_corners[1] = QPointF(right, top);
    m_corners[2] = QPointF(right, bottom);
    m_corners[3] = QPointF(left, bottom);
}

double Rectangle::width() const
{
    return std::hypot(m_corners[1].x() - m_corners[0].x(), m_corners[1].y() - m_corners[0].y());
}

double Rectangle::height() const
{
    return std::hypot(m_corners[3].x() - m_corners[0].x(), m_corners[3].y() - m_corners[0].y());
}

void Rectangle::draw(QPainter* painter) const
{
    if (painter == nullptr)
    {
        return;
    }
    painter->save();
    painter->setPen(m_style.toPen());
    painter->setBrush(Qt::NoBrush);
    painter->drawPolygon(m_corners.data(), 4);
    painter->restore();
}

QRectF Rectangle::boundingRect() const
{
    double minX = m_corners[0].x();
    double maxX = m_corners[0].x();
    double minY = m_corners[0].y();
    double maxY = m_corners[0].y();

    for (size_t i = 1; i < m_corners.size(); ++i)
    {
        minX = std::min(minX, m_corners[i].x());
        maxX = std::max(maxX, m_corners[i].x());
        minY = std::min(minY, m_corners[i].y());
        maxY = std::max(maxY, m_corners[i].y());
    }
    return QRectF(QPointF(minX, minY), QPointF(maxX, maxY));
}

bool Rectangle::contains(const QPointF& point, double tolerance) const
{
    for (size_t i = 0; i < 4; ++i)
    {
        const QPointF& a = m_corners[i];
        const QPointF& b = m_corners[(i + 1) % 4];
        if (distanceToSegment(point, a, b) <= tolerance)
        {
            return true;
        }
    }
    return false;
}

void Rectangle::transform(const Matrix3x3& matrix)
{
    if (!matrix.isFinite())
    {
        return;
    }
    for (QPointF& corner : m_corners)
    {
        corner = matrix.map(corner);
    }
}

QPointF Rectangle::center() const
{
    return (m_corners[0] + m_corners[1] + m_corners[2] + m_corners[3]) * 0.25;
}

std::vector<QPointF> Rectangle::controlPoints() const
{
    return { m_corners[0], m_corners[1], m_corners[2], m_corners[3] };
}

std::shared_ptr<Shape> Rectangle::clone() const
{
    auto copy = std::make_shared<Rectangle>(m_corners);
    copyBasePropertiesTo(*copy);
    return copy;
}

bool Rectangle::copyGeometryFrom(const Shape& other)
{
    if (other.type() != ShapeType::Rectangle)
    {
        return false;
    }
    const auto& src = static_cast<const Rectangle&>(other);
    m_corners = src.m_corners;
    return true;
}

QJsonObject Rectangle::toJson() const
{
    QJsonArray cornersArray;
    for (const QPointF& pt : m_corners)
    {
        QJsonObject p;
        p["x"] = pt.x();
        p["y"] = pt.y();
        cornersArray.append(p);
    }

    QJsonObject geom;
    geom["corners"] = cornersArray;
    return buildBaseJson(geom);
}

} // namespace Core
