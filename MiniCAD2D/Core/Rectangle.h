#pragma once

#include "Core/Shape.h"

#include <array>

namespace Core
{

class Rectangle : public Shape
{
public:
    Rectangle();
    Rectangle(const QPointF& p1, const QPointF& p2);
    explicit Rectangle(const std::array<QPointF, 4>& corners);

    void setFromOppositeCorners(const QPointF& p1, const QPointF& p2);
    const std::array<QPointF, 4>& corners() const { return m_corners; }
    void setCorners(const std::array<QPointF, 4>& corners) { m_corners = corners; }

    double width() const;
    double height() const;

    ShapeType type() const override { return ShapeType::Rectangle; }
    QString typeName() const override { return "Rectangle"; }

    void draw(QPainter* painter) const override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point, double tolerance = 5.0) const override;
    void transform(const Matrix3x3& matrix) override;

    QPointF center() const override;
    std::vector<QPointF> controlPoints() const override;
    std::shared_ptr<Shape> clone() const override;
    bool copyGeometryFrom(const Shape& other) override;
    QJsonObject toJson() const override;

private:
    // Ordered corners: top-left, top-right, bottom-right, bottom-left (supports arbitrary rotation)
    std::array<QPointF, 4> m_corners;
};

} // namespace Core
