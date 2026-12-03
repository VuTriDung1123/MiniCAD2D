#pragma once

#include "Core/Shape.h"

namespace Core
{

class Line : public Shape
{
public:
    Line() = default;
    Line(const QPointF& start, const QPointF& end);

    const QPointF& startPoint() const { return m_start; }
    void setStartPoint(const QPointF& pt) { m_start = pt; }

    const QPointF& endPoint() const { return m_end; }
    void setEndPoint(const QPointF& pt) { m_end = pt; }

    double length() const;

    ShapeType type() const override { return ShapeType::Line; }
    QString typeName() const override { return "Line"; }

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
    QPointF m_start;
    QPointF m_end;
};

} // namespace Core
