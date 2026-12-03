#include "UI/ShapeGraphicsItem.h"

#include <QPainter>
#include <QPen>
#include <algorithm>
#include <utility>

ShapeGraphicsItem::ShapeGraphicsItem(std::shared_ptr<Core::Shape> shape, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , m_shape(std::move(shape))
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
}

void ShapeGraphicsItem::syncGeometry()
{
    prepareGeometryChange();
    update();
}

QRectF ShapeGraphicsItem::boundingRect() const
{
    if (m_shape == nullptr)
    {
        return QRectF();
    }
    const double margin = std::max(6.0, m_shape->style().lineweight + 4.0);
    return m_shape->boundingRect().adjusted(-margin, -margin, margin, margin);
}

void ShapeGraphicsItem::paint(QPainter* painter,
                              const QStyleOptionGraphicsItem* /*option*/,
                              QWidget* /*widget*/)
{
    if (painter == nullptr || m_shape == nullptr)
    {
        return;
    }

    m_shape->draw(painter);

    if (isSelected())
    {
        painter->save();
        QPen highlightPen(QColor("#4DA6FF"));
        highlightPen.setWidthF(1.0);
        highlightPen.setStyle(Qt::DashLine);
        highlightPen.setCosmetic(true);
        painter->setPen(highlightPen);
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(m_shape->boundingRect());
        painter->restore();
    }
}
