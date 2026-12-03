#include "UI/CadCanvasView.h"
#include "UI/ShapeGraphicsItem.h"
#include "UI/States/SelectState.h"

#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{

double computeAdaptiveGridStep(double zoomFactor)
{
    const double targetSceneSpacing = 24.0 / std::max(zoomFactor, 1e-6);
    const double magnitude = std::pow(10.0, std::floor(std::log10(targetSceneSpacing)));
    const double normalized = targetSceneSpacing / magnitude;

    if (normalized < 1.5)
    {
        return magnitude;
    }
    if (normalized < 3.5)
    {
        return 2.0 * magnitude;
    }
    if (normalized < 7.5)
    {
        return 5.0 * magnitude;
    }
    return 10.0 * magnitude;
}

} // namespace

CadCanvasView::CadCanvasView(QWidget* parent)
    : QGraphicsView(parent)
{
    m_scene = new QGraphicsScene(this);
    m_scene->setItemIndexMethod(QGraphicsScene::BspTreeIndex);
    m_scene->setSceneRect(-50000.0, -50000.0, 100000.0, 100000.0);
    setScene(m_scene);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::Antialiasing, true);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setDragMode(QGraphicsView::NoDrag);

    setState(std::make_unique<SelectState>());
    centerOn(0.0, 0.0);
}

CadCanvasView::~CadCanvasView()
{
    if (m_state != nullptr)
    {
        m_state->onExit(this);
    }
}

void CadCanvasView::setDocument(Core::Document* document)
{
    m_document = document;
    rebuildFromDocument();
}

void CadCanvasView::setState(std::unique_ptr<ICanvasState> state)
{
    if (m_state != nullptr)
    {
        m_state->onExit(this);
    }
    m_state = std::move(state);
    if (m_state != nullptr)
    {
        m_state->onEnter(this);
    }
    invalidateOverlay();
}

ToolMode CadCanvasView::currentToolMode() const
{
    return m_state != nullptr ? m_state->toolMode() : ToolMode::Select;
}

void CadCanvasView::cancelCurrentState()
{
    if (m_state != nullptr)
    {
        m_state->cancel(this);
    }
}

void CadCanvasView::rebuildFromDocument()
{
    m_shapeItems.clear();
    m_scene->clear();

    if (m_document == nullptr)
    {
        return;
    }

    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        addShapeItem(shape);
    }
}

bool CadCanvasView::commitNewShape(const std::shared_ptr<Core::Shape>& shape)
{
    if (m_document == nullptr || shape == nullptr)
    {
        return false;
    }

    const QString targetLayer = shape->layer().isEmpty() ? m_document->activeLayerName() : shape->layer();
    if (m_document->isLayerLocked(targetLayer))
    {
        emitStatusMessage(QString("Cannot draw on locked layer '%1'.").arg(targetLayer));
        return false;
    }

    shape->setLayer(targetLayer);
    m_document->addShape(shape);
    addShapeItem(shape);
    emit shapeCreated(shape);
    emitStatusMessage(QString("Created %1 (%2) on layer '%3'.")
                          .arg(shape->typeName(), shape->id(), shape->layer()));
    return true;
}

ShapeGraphicsItem* CadCanvasView::addShapeItem(const std::shared_ptr<Core::Shape>& shape)
{
    if (shape == nullptr)
    {
        return nullptr;
    }

    auto* item = new ShapeGraphicsItem(shape);
    if (m_document != nullptr)
    {
        item->setVisible(m_document->isLayerVisible(shape->layer()));
    }
    m_scene->addItem(item);

    if (!shape->id().isEmpty())
    {
        m_shapeItems.insert(shape->id(), item);
    }
    return item;
}

bool CadCanvasView::removeShapeItem(const QString& shapeId)
{
    auto it = m_shapeItems.find(shapeId);
    if (it == m_shapeItems.end())
    {
        return false;
    }

    ShapeGraphicsItem* item = it.value();
    m_shapeItems.erase(it);
    if (item != nullptr)
    {
        m_scene->removeItem(item);
        delete item;
    }
    return true;
}

ShapeGraphicsItem* CadCanvasView::findShapeItem(const QString& shapeId) const
{
    return m_shapeItems.value(shapeId, nullptr);
}

void CadCanvasView::refreshLayerVisibility()
{
    if (m_document == nullptr)
    {
        return;
    }
    for (auto it = m_shapeItems.cbegin(); it != m_shapeItems.cend(); ++it)
    {
        ShapeGraphicsItem* item = it.value();
        if (item != nullptr && item->coreShape() != nullptr)
        {
            item->setVisible(m_document->isLayerVisible(item->coreShape()->layer()));
        }
    }
}

void CadCanvasView::resetView()
{
    resetTransform();
    centerOn(0.0, 0.0);
    emit zoomChanged(currentZoom());
}

double CadCanvasView::currentZoom() const
{
    return transform().m11();
}

double CadCanvasView::pickToleranceInScene() const
{
    return 8.0 / std::max(currentZoom(), 1e-6);
}

void CadCanvasView::invalidateOverlay()
{
    if (viewport() != nullptr)
    {
        viewport()->update();
    }
}

void CadCanvasView::emitStatusMessage(const QString& message)
{
    emit statusMessage(message);
}

void CadCanvasView::drawBackground(QPainter* painter, const QRectF& rect)
{
    painter->fillRect(rect, QColor("#1E2832"));

    const double zoom = std::max(currentZoom(), 1e-6);
    const double minorStep = computeAdaptiveGridStep(zoom);
    const double majorStep = minorStep * 5.0;

    const double widthLines = rect.width() / minorStep;
    const double heightLines = rect.height() / minorStep;
    if (widthLines > 2000.0 || heightLines > 2000.0)
    {
        return;
    }

    const double left = std::floor(rect.left() / minorStep) * minorStep;
    const double right = std::ceil(rect.right() / minorStep) * minorStep;
    const double top = std::floor(rect.top() / minorStep) * minorStep;
    const double bottom = std::ceil(rect.bottom() / minorStep) * minorStep;

    QPen minorPen(QColor("#253240"));
    minorPen.setWidthF(1.0);
    minorPen.setCosmetic(true);

    QPen majorPen(QColor("#314254"));
    majorPen.setWidthF(1.0);
    majorPen.setCosmetic(true);

    painter->setPen(minorPen);
    for (double x = left; x <= right; x += minorStep)
    {
        painter->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
    }
    for (double y = top; y <= bottom; y += minorStep)
    {
        painter->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
    }

    const double majorLeft = std::floor(rect.left() / majorStep) * majorStep;
    const double majorTop = std::floor(rect.top() / majorStep) * majorStep;

    painter->setPen(majorPen);
    for (double x = majorLeft; x <= right; x += majorStep)
    {
        painter->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
    }
    for (double y = majorTop; y <= bottom; y += majorStep)
    {
        painter->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
    }

    if (rect.top() <= 0.0 && rect.bottom() >= 0.0)
    {
        QPen xAxisPen(QColor("#9E4B4B"));
        xAxisPen.setWidthF(1.5);
        xAxisPen.setCosmetic(true);
        painter->setPen(xAxisPen);
        painter->drawLine(QPointF(rect.left(), 0.0), QPointF(rect.right(), 0.0));
    }
    if (rect.left() <= 0.0 && rect.right() >= 0.0)
    {
        QPen yAxisPen(QColor("#4B9E68"));
        yAxisPen.setWidthF(1.5);
        yAxisPen.setCosmetic(true);
        painter->setPen(yAxisPen);
        painter->drawLine(QPointF(0.0, rect.top()), QPointF(0.0, rect.bottom()));
    }
}

void CadCanvasView::drawForeground(QPainter* painter, const QRectF& /*rect*/)
{
    if (m_state != nullptr)
    {
        m_state->paintOverlay(painter, this);
    }
}

void CadCanvasView::wheelEvent(QWheelEvent* event)
{
    const int deltaY = event->angleDelta().y();
    if (deltaY == 0)
    {
        event->ignore();
        return;
    }

    constexpr double kZoomStep = 1.15;
    const double rawFactor = deltaY > 0 ? kZoomStep : (1.0 / kZoomStep);
    const double current = currentZoom();
    const double target = std::clamp(current * rawFactor, kMinZoom, kMaxZoom);
    const double appliedFactor = target / current;

    if (std::abs(appliedFactor - 1.0) > 1e-6)
    {
        scale(appliedFactor, appliedFactor);
        emit zoomChanged(currentZoom());
    }

    emit cursorScenePosChanged(mapToScene(event->position().toPoint()));
    event->accept();
}

void CadCanvasView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton ||
        (m_spacePressed && event->button() == Qt::LeftButton))
    {
        beginPan(event->pos());
        event->accept();
        return;
    }

    if (m_state != nullptr)
    {
        m_state->onMousePress(this, mapToScene(event->pos()), event->button(), event->modifiers());
        event->accept();
        return;
    }

    QGraphicsView::mousePressEvent(event);
}

void CadCanvasView::mouseMoveEvent(QMouseEvent* event)
{
    if (m_isPanning)
    {
        const QPoint delta = event->pos() - m_lastPanPos;
        m_lastPanPos = event->pos();

        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());

        emit cursorScenePosChanged(mapToScene(event->pos()));
        event->accept();
        return;
    }

    const QPointF scenePos = mapToScene(event->pos());
    emit cursorScenePosChanged(scenePos);

    if (m_state != nullptr)
    {
        m_state->onMouseMove(this, scenePos, event->modifiers());
        event->accept();
        return;
    }

    QGraphicsView::mouseMoveEvent(event);
}

void CadCanvasView::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_isPanning &&
        (event->button() == Qt::MiddleButton || event->button() == Qt::LeftButton))
    {
        endPan();
        event->accept();
        return;
    }

    if (m_state != nullptr)
    {
        m_state->onMouseRelease(this, mapToScene(event->pos()), event->button(), event->modifiers());
        event->accept();
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void CadCanvasView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (!m_isPanning && m_state != nullptr)
    {
        m_state->onMouseDoubleClick(this, mapToScene(event->pos()), event->button());
        event->accept();
        return;
    }

    QGraphicsView::mouseDoubleClickEvent(event);
}

void CadCanvasView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat())
    {
        m_spacePressed = true;
        if (!m_isPanning)
        {
            m_cursorBeforePan = cursor().shape();
            setCursor(Qt::OpenHandCursor);
        }
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Escape)
    {
        cancelCurrentState();
        if (currentToolMode() != ToolMode::Select)
        {
            emit requestToolMode(ToolMode::Select);
        }
        event->accept();
        return;
    }

    if (m_state != nullptr)
    {
        m_state->onKeyPress(this, event->key(), event->modifiers());
    }

    QGraphicsView::keyPressEvent(event);
}

void CadCanvasView::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat())
    {
        m_spacePressed = false;
        if (!m_isPanning)
        {
            setCursor(m_cursorBeforePan);
        }
        event->accept();
        return;
    }

    QGraphicsView::keyReleaseEvent(event);
}

void CadCanvasView::beginPan(const QPoint& screenPos)
{
    if (!m_spacePressed)
    {
        m_cursorBeforePan = cursor().shape();
    }
    m_isPanning = true;
    m_lastPanPos = screenPos;
    setCursor(Qt::ClosedHandCursor);
}

void CadCanvasView::endPan()
{
    m_isPanning = false;
    setCursor(m_spacePressed ? Qt::OpenHandCursor : m_cursorBeforePan);
}
