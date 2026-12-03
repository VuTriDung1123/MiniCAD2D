#pragma once

#include "Core/Shape.h"

namespace Core
{

class Circle : public Shape
{
public:
    Circle() = default;
    Circle(const QPointF& center, double radius);

    const QPointF& centerPoint() const { return m_center; }
    void setCenterPoint(const QPointF& center) { m_center = center; }

    double radius() const { return m_radius; }
    void setRadius(double radius);

    ShapeType type() const override { return ShapeType::Circle; }
    QString typeName() const override { return "Circle"; }

    void draw(QPainter* painter) const override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point, double tolerance = 5.0) const override;
    void transform(const Matrix3x3& matrix) override;

    QPointF center() const override { return m_center; }
    std::vector<QPointF> controlPoints() const override;
    std::shared_ptr<Shape> clone() const override;
    bool copyGeometryFrom(const Shape& other) override;
    QJsonObject toJson() const override;

private:
    QPointF m_center;
    double m_radius = 0.0;
};

} // namespace Core
