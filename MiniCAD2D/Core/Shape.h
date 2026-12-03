#pragma once

#include "Core/Matrix3x3.h"

#include <QColor>
#include <QJsonObject>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <memory>
#include <vector>

namespace Core
{

enum class ShapeType
{
    Line,
    Rectangle,
    Circle,
    Polygon
};

enum class LineType
{
    Continuous,
    Dashed
};

struct ShapeStyle
{
    QColor color = QColor("#FFFFFF");
    double lineweight = 1.5;
    LineType linetype = LineType::Continuous;

    QPen toPen() const;
    QJsonObject toJson() const;
    static ShapeStyle fromJson(const QJsonObject& obj);
};

QString shapeTypeToString(ShapeType type);
bool shapeTypeFromString(const QString& text, ShapeType& outType);

QString lineTypeToString(LineType type);
LineType lineTypeFromString(const QString& text);

class Shape
{
public:
    virtual ~Shape() = default;

    const QString& id() const { return m_id; }
    void setId(const QString& id) { m_id = id; }

    const QString& layer() const { return m_layer; }
    void setLayer(const QString& layer) { m_layer = layer; }

    const ShapeStyle& style() const { return m_style; }
    void setStyle(const ShapeStyle& style) { m_style = style; }

    virtual ShapeType type() const = 0;
    virtual QString typeName() const = 0;

    virtual void draw(QPainter* painter) const = 0;
    virtual QRectF boundingRect() const = 0;
    virtual bool contains(const QPointF& point, double tolerance = 5.0) const = 0;
    virtual void transform(const Matrix3x3& matrix) = 0;

    virtual QPointF center() const = 0;
    virtual std::vector<QPointF> controlPoints() const = 0;
    virtual std::shared_ptr<Shape> clone() const = 0;
    virtual bool copyGeometryFrom(const Shape& other) = 0;
    virtual QJsonObject toJson() const = 0;

    // Convenience wrappers using Matrix3x3
    void move(double dx, double dy);
    void rotate(double angleDegrees);
    void rotateAround(const QPointF& pivot, double angleDegrees);
    void scale(double sx, double sy);
    void scaleAround(const QPointF& pivot, double sx, double sy);

    static double distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b);

protected:
    QJsonObject buildBaseJson(const QJsonObject& geometry) const;
    void copyBasePropertiesTo(Shape& target) const;

    QString m_id;
    QString m_layer = "0";
    ShapeStyle m_style;
};

} // namespace Core
