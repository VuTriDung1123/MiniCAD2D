#pragma once

#include "Core/Shape.h"

#include <vector>

namespace Core
{

class Polygon : public Shape
{
public:
    Polygon() = default;
    explicit Polygon(const std::vector<QPointF>& points, bool closed = true);

    const std::vector<QPointF>& points() const { return m_points; }
    void setPoints(const std::vector<QPointF>& points) { m_points = points; }
    void addPoint(const QPointF& pt) { m_points.push_back(pt); }

    bool isClosed() const { return m_closed; }
    void setClosed(bool closed) { m_closed = closed; }

    ShapeType type() const override { return ShapeType::Polygon; }
    QString typeName() const override { return "Polygon"; }

    void draw(QPainter* painter) const override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point, double tolerance = 5.0) const override;
    void transform(const Matrix3x3& matrix) override;

    QPointF center() const override;
    std::vector<QPointF> controlPoints() const override { return m_points; }
    std::shared_ptr<Shape> clone() const override;
    bool copyGeometryFrom(const Shape& other) override;
    QJsonObject toJson() const override;

private:
    std::vector<QPointF> m_points;
    bool m_closed = true;
};

} // namespace Core
