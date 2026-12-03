#pragma once

#include "Core/Shape.h"

#include <QGraphicsItem>
#include <memory>

class ShapeGraphicsItem : public QGraphicsItem
{
public:
    enum
    {
        Type = UserType + 1
    };

    explicit ShapeGraphicsItem(std::shared_ptr<Core::Shape> shape, QGraphicsItem* parent = nullptr);

    int type() const override { return Type; }

    std::shared_ptr<Core::Shape> coreShape() const { return m_shape; }
    void syncGeometry();

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

private:
    std::shared_ptr<Core::Shape> m_shape;
};
