#include "UI/CadCanvasView.h"
#include "Commands/AddShapeCommand.h"
#include "Commands/DeleteShapeCommand.h"
#include "Commands/ModifyStyleCommand.h"
#include "Commands/TransformShapeCommand.h"
#include "UI/ShapeGraphicsItem.h"
#include "UI/States/SelectState.h"

#include <QGraphicsScene>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QVector>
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
    , m_palette(ThemeManager::canvasPalette(AppTheme::Dark))
{
    m_scene = new QGraphicsScene(this);
    m_scene->setItemIndexMethod(QGraphicsScene::BspTreeIndex);
    m_scene->setBspTreeDepth(10);
    m_scene->setSceneRect(-50000.0, -50000.0, 100000.0, 100000.0);
    setScene(m_scene);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::Antialiasing, true);
    setOptimizationFlag(QGraphicsView::DontSavePainterState, true);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setDragMode(QGraphicsView::NoDrag);

    m_activeStyle.color = m_palette.defaultStroke;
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
    m_selectedIds.clear();
    m_shapeItems.clear();
    m_scene->clear();

    if (m_document == nullptr)
    {
        emit selectionChanged();
        return;
    }

    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        addShapeItem(shape);
    }
    emit selectionChanged();
}

void CadCanvasView::syncSceneWithDocument()
{
    if (m_document == nullptr)
    {
        rebuildFromDocument();
        return;
    }

    QSet<QString> docIds;
    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        if (shape != nullptr)
        {
            docIds.insert(shape->id());
        }
    }

    // Remove scene items no longer in document
    const QStringList existingKeys = m_shapeItems.keys();
    for (const QString& id : existingKeys)
    {
        if (!docIds.contains(id))
        {
            removeShapeItem(id);
        }
    }

    // Add missing items and sync geometry/visibility for existing ones
    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        if (shape == nullptr)
        {
            continue;
        }
        ShapeGraphicsItem* item = findShapeItem(shape->id());
        if (item == nullptr)
        {
            addShapeItem(shape);
        }
        else
        {
            item->setVisible(m_document->isLayerVisible(shape->layer()));
            item->syncGeometry();
        }
    }

    // Prune selection of deleted/hidden/locked shapes
    const QStringList selIds = selectedShapeIds();
    for (const QString& id : selIds)
    {
        auto shape = m_document->findShape(id);
        if (shape == nullptr ||
            !m_document->isLayerVisible(shape->layer()) ||
            m_document->isLayerLocked(shape->layer()))
        {
            m_selectedIds.remove(id);
        }
    }

    syncSelectionVisuals();
    emit selectionChanged();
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
    if (shape->id().isEmpty())
    {
        shape->setId(m_document->generateNextShapeId());
    }

    if (m_history != nullptr)
    {
        m_history->executeCommand(std::make_unique<Commands::AddShapeCommand>(*m_document, shape));
    }
    else
    {
        m_document->addShape(shape);
    }

    addShapeItem(shape);
    emit shapeCreated(shape);
    emit documentModified();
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
    m_selectedIds.remove(shapeId);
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

void CadCanvasView::syncShapeItem(const QString& shapeId)
{
    ShapeGraphicsItem* item = findShapeItem(shapeId);
    if (item != nullptr)
    {
        item->syncGeometry();
    }
}

void CadCanvasView::syncSelectedShapeItems()
{
    for (const QString& id : m_selectedIds)
    {
        syncShapeItem(id);
    }
    invalidateOverlay();
}

void CadCanvasView::refreshLayerVisibility()
{
    if (m_document == nullptr)
    {
        return;
    }

    bool selectionChangedFlag = false;
    for (auto it = m_shapeItems.cbegin(); it != m_shapeItems.cend(); ++it)
    {
        ShapeGraphicsItem* item = it.value();
        if (item != nullptr && item->coreShape() != nullptr)
        {
            const QString& layerName = item->coreShape()->layer();
            const bool visible = m_document->isLayerVisible(layerName);
            const bool locked = m_document->isLayerLocked(layerName);
            item->setVisible(visible);

            // Deselect shapes on hidden or newly locked layers
            if ((!visible || locked) && m_selectedIds.remove(it.key()))
            {
                item->setSelected(false);
                selectionChangedFlag = true;
            }
        }
    }

    if (selectionChangedFlag)
    {
        emit selectionChanged();
    }
    invalidateOverlay();
}

std::shared_ptr<Core::Shape> CadCanvasView::hitTestShape(const QPointF& scenePos) const
{
    if (m_document == nullptr)
    {
        return nullptr;
    }

    const double tol = pickToleranceInScene();
    const auto& shapes = m_document->shapes();
    // Iterate in reverse so topmost drawn shapes get priority
    for (auto it = shapes.rbegin(); it != shapes.rend(); ++it)
    {
        const std::shared_ptr<Core::Shape>& shape = *it;
        if (shape == nullptr)
        {
            continue;
        }
        if (!m_document->isLayerVisible(shape->layer()) || m_document->isLayerLocked(shape->layer()))
        {
            continue;
        }
        if (shape->contains(scenePos, tol))
        {
            return shape;
        }
    }
    return nullptr;
}

std::vector<std::shared_ptr<Core::Shape>> CadCanvasView::shapesInRect(const QRectF& sceneRect) const
{
    std::vector<std::shared_ptr<Core::Shape>> result;
    if (m_document == nullptr)
    {
        return result;
    }

    const QRectF normalized = sceneRect.normalized();
    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        if (shape == nullptr)
        {
            continue;
        }
        if (!m_document->isLayerVisible(shape->layer()) || m_document->isLayerLocked(shape->layer()))
        {
            continue;
        }
        if (normalized.intersects(shape->boundingRect()))
        {
            result.push_back(shape);
        }
    }
    return result;
}

std::vector<std::shared_ptr<Core::Shape>> CadCanvasView::selectedShapes() const
{
    std::vector<std::shared_ptr<Core::Shape>> result;
    if (m_document == nullptr || m_selectedIds.isEmpty())
    {
        return result;
    }

    for (const std::shared_ptr<Core::Shape>& shape : m_document->shapes())
    {
        if (shape != nullptr && m_selectedIds.contains(shape->id()))
        {
            result.push_back(shape);
        }
    }
    return result;
}

QStringList CadCanvasView::selectedShapeIds() const
{
    return QStringList(m_selectedIds.cbegin(), m_selectedIds.cend());
}

void CadCanvasView::clearSelection()
{
    if (m_selectedIds.isEmpty())
    {
        return;
    }
    m_selectedIds.clear();
    syncSelectionVisuals();
    emit selectionChanged();
}

void CadCanvasView::selectShape(const QString& shapeId, bool additive)
{
    if (!additive)
    {
        m_selectedIds.clear();
    }
    if (!shapeId.isEmpty() && m_shapeItems.contains(shapeId))
    {
        m_selectedIds.insert(shapeId);
    }
    syncSelectionVisuals();
    emit selectionChanged();
}

void CadCanvasView::toggleShapeSelection(const QString& shapeId)
{
    if (shapeId.isEmpty() || !m_shapeItems.contains(shapeId))
    {
        return;
    }
    if (m_selectedIds.contains(shapeId))
    {
        m_selectedIds.remove(shapeId);
    }
    else
    {
        m_selectedIds.insert(shapeId);
    }
    syncSelectionVisuals();
    emit selectionChanged();
}

void CadCanvasView::setSelectedShapeIds(const QStringList& ids)
{
    m_selectedIds.clear();
    for (const QString& id : ids)
    {
        if (m_shapeItems.contains(id))
        {
            m_selectedIds.insert(id);
        }
    }
    syncSelectionVisuals();
    emit selectionChanged();
}

QRectF CadCanvasView::selectionBoundingRect() const
{
    const auto shapes = selectedShapes();
    if (shapes.empty())
    {
        return QRectF();
    }

    QRectF bounds = shapes[0]->boundingRect();
    for (size_t i = 1; i < shapes.size(); ++i)
    {
        bounds = bounds.united(shapes[i]->boundingRect());
    }
    return bounds;
}

bool CadCanvasView::applyTransformToSelection(const Core::Matrix3x3& matrix, const QString& label)
{
    if (m_document == nullptr || !matrix.isFinite())
    {
        return false;
    }

    std::vector<std::shared_ptr<Core::Shape>> unlocked;
    for (const std::shared_ptr<Core::Shape>& shape : selectedShapes())
    {
        if (shape != nullptr && !m_document->isLayerLocked(shape->layer()))
        {
            unlocked.push_back(shape);
        }
    }

    if (unlocked.empty())
    {
        return false;
    }

    if (m_history != nullptr)
    {
        m_history->executeCommand(
            Commands::TransformShapeCommand::fromMatrix(*m_document, unlocked, matrix, label));
    }
    else
    {
        for (const std::shared_ptr<Core::Shape>& shape : unlocked)
        {
            shape->transform(matrix);
        }
        m_document->setDirty(true);
    }

    for (const std::shared_ptr<Core::Shape>& shape : unlocked)
    {
        syncShapeItem(shape->id());
    }

    invalidateOverlay();
    emit documentModified();
    return true;
}

void CadCanvasView::recordInteractiveTransform(
    const std::vector<std::pair<std::shared_ptr<Core::Shape>, std::shared_ptr<Core::Shape>>>& beforeSnapshots,
    const QString& label)
{
    if (m_document == nullptr || beforeSnapshots.empty())
    {
        return;
    }

    if (m_history != nullptr)
    {
        std::vector<Commands::TransformShapeCommand::Entry> entries;
        entries.reserve(beforeSnapshots.size());
        for (const auto& pair : beforeSnapshots)
        {
            if (pair.first != nullptr && pair.second != nullptr)
            {
                Commands::TransformShapeCommand::Entry entry;
                entry.target = pair.first;
                entry.beforeState = pair.second;
                entry.afterState = pair.first->clone();
                entries.push_back(std::move(entry));
            }
        }
        if (!entries.empty())
        {
            m_history->pushExecutedCommand(
                std::make_unique<Commands::TransformShapeCommand>(*m_document, std::move(entries), label));
        }
    }

    notifyDocumentModified();
}

int CadCanvasView::deleteSelectedShapes()
{
    if (m_document == nullptr || m_selectedIds.isEmpty())
    {
        return 0;
    }

    std::vector<std::shared_ptr<Core::Shape>> toDelete;
    for (const std::shared_ptr<Core::Shape>& shape : selectedShapes())
    {
        if (shape != nullptr && !m_document->isLayerLocked(shape->layer()))
        {
            toDelete.push_back(shape);
        }
    }

    if (toDelete.empty())
    {
        return 0;
    }

    if (m_history != nullptr)
    {
        m_history->executeCommand(std::make_unique<Commands::DeleteShapeCommand>(*m_document, toDelete));
    }
    else
    {
        for (const std::shared_ptr<Core::Shape>& shape : toDelete)
        {
            m_document->removeShape(shape->id());
        }
    }

    for (const std::shared_ptr<Core::Shape>& shape : toDelete)
    {
        removeShapeItem(shape->id());
    }

    const int removedCount = static_cast<int>(toDelete.size());
    emit selectionChanged();
    emit documentModified();
    emitStatusMessage(QString("Deleted %1 shape(s).").arg(removedCount));
    invalidateOverlay();
    return removedCount;
}

void CadCanvasView::applyStyleToSelection(const Core::ShapeStyle& style)
{
    m_activeStyle = style;
    if (m_document == nullptr || m_selectedIds.isEmpty())
    {
        return;
    }

    std::vector<Commands::ModifyStyleCommand::Entry> entries;
    for (const std::shared_ptr<Core::Shape>& shape : selectedShapes())
    {
        if (shape != nullptr && !m_document->isLayerLocked(shape->layer()))
        {
            Commands::ModifyStyleCommand::Entry e;
            e.target = shape;
            e.oldStyle = shape->style();
            e.newStyle = style;
            e.oldLayer = shape->layer();
            e.newLayer = shape->layer();
            entries.push_back(std::move(e));
        }
    }

    if (entries.empty())
    {
        return;
    }

    if (m_history != nullptr)
    {
        m_history->executeCommand(
            std::make_unique<Commands::ModifyStyleCommand>(*m_document, std::move(entries), "Change Style"));
    }
    else
    {
        for (const auto& e : entries)
        {
            e.target->setStyle(style);
        }
        m_document->setDirty(true);
    }

    syncSelectedShapeItems();
    emit documentModified();
}

void CadCanvasView::moveSelectionToLayer(const QString& layerName)
{
    if (m_document == nullptr || m_document->findLayer(layerName) == nullptr)
    {
        return;
    }

    std::vector<Commands::ModifyStyleCommand::Entry> entries;
    for (const std::shared_ptr<Core::Shape>& shape : selectedShapes())
    {
        if (shape != nullptr && !m_document->isLayerLocked(shape->layer()) && shape->layer() != layerName)
        {
            Commands::ModifyStyleCommand::Entry e;
            e.target = shape;
            e.oldStyle = shape->style();
            e.newStyle = shape->style();
            e.oldLayer = shape->layer();
            e.newLayer = layerName;
            entries.push_back(std::move(e));
        }
    }

    if (entries.empty())
    {
        return;
    }

    if (m_history != nullptr)
    {
        m_history->executeCommand(
            std::make_unique<Commands::ModifyStyleCommand>(*m_document, std::move(entries), "Change Layer"));
    }
    else
    {
        for (const auto& e : entries)
        {
            e.target->setLayer(layerName);
        }
        m_document->setDirty(true);
    }

    refreshLayerVisibility();
    emit documentModified();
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

void CadCanvasView::notifyDocumentModified()
{
    if (m_document != nullptr)
    {
        m_document->setDirty(true);
    }
    emit documentModified();
}

void CadCanvasView::setCanvasPalette(const CanvasPalette& palette)
{
    // If active stroke was still the old default stroke, adapt it to remain legible on new theme
    if (m_activeStyle.color == m_palette.defaultStroke)
    {
        m_activeStyle.color = palette.defaultStroke;
    }
    m_palette = palette;
    invalidateOverlay();
}

void CadCanvasView::drawBackground(QPainter* painter, const QRectF& rect)
{
    painter->fillRect(rect, m_palette.background);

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

    // Batch grid segments for 60 FPS rasterization performance
    QVector<QLineF> minorLines;
    minorLines.reserve(static_cast<int>(widthLines + heightLines) + 8);
    for (double x = left; x <= right; x += minorStep)
    {
        minorLines.append(QLineF(x, rect.top(), x, rect.bottom()));
    }
    for (double y = top; y <= bottom; y += minorStep)
    {
        minorLines.append(QLineF(rect.left(), y, rect.right(), y));
    }

    QPen minorPen(m_palette.minorGrid);
    minorPen.setWidthF(1.0);
    minorPen.setCosmetic(true);
    painter->setPen(minorPen);
    painter->drawLines(minorLines);

    const double majorLeft = std::floor(rect.left() / majorStep) * majorStep;
    const double majorTop = std::floor(rect.top() / majorStep) * majorStep;

    QVector<QLineF> majorLines;
    majorLines.reserve(static_cast<int>((widthLines + heightLines) / 5.0) + 8);
    for (double x = majorLeft; x <= right; x += majorStep)
    {
        majorLines.append(QLineF(x, rect.top(), x, rect.bottom()));
    }
    for (double y = majorTop; y <= bottom; y += majorStep)
    {
        majorLines.append(QLineF(rect.left(), y, rect.right(), y));
    }

    QPen majorPen(m_palette.majorGrid);
    majorPen.setWidthF(1.0);
    majorPen.setCosmetic(true);
    painter->setPen(majorPen);
    painter->drawLines(majorLines);

    if (rect.top() <= 0.0 && rect.bottom() >= 0.0)
    {
        QPen xAxisPen(m_palette.xAxis);
        xAxisPen.setWidthF(1.5);
        xAxisPen.setCosmetic(true);
        painter->setPen(xAxisPen);
        painter->drawLine(QPointF(rect.left(), 0.0), QPointF(rect.right(), 0.0));
    }
    if (rect.left() <= 0.0 && rect.right() >= 0.0)
    {
        QPen yAxisPen(m_palette.yAxis);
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
        else
        {
            clearSelection();
        }
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Delete && hasSelection())
    {
        deleteSelectedShapes();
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

void CadCanvasView::syncSelectionVisuals()
{
    for (auto it = m_shapeItems.cbegin(); it != m_shapeItems.cend(); ++it)
    {
        if (it.value() != nullptr)
        {
            it.value()->setSelected(m_selectedIds.contains(it.key()));
        }
    }
    invalidateOverlay();
}
