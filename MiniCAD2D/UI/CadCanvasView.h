#pragma once

#include "Commands/HistoryManager.h"
#include "Core/Document.h"
#include "Core/Matrix3x3.h"
#include "Core/Shape.h"
#include "UI/States/ICanvasState.h"
#include "UI/ThemeManager.h"

#include <QGraphicsView>
#include <QHash>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QSet>
#include <QString>
#include <QStringList>
#include <memory>
#include <vector>

class QGraphicsScene;
class ShapeGraphicsItem;

class CadCanvasView : public QGraphicsView
{
    Q_OBJECT

public:
    static constexpr double kMinZoom = 0.05;
    static constexpr double kMaxZoom = 50.0;

    explicit CadCanvasView(QWidget* parent = nullptr);
    ~CadCanvasView() override;

    void setDocument(Core::Document* document);
    Core::Document* document() const { return m_document; }

    void setHistoryManager(Commands::HistoryManager* history) { m_history = history; }
    Commands::HistoryManager* historyManager() const { return m_history; }

    // State Pattern management
    void setState(std::unique_ptr<ICanvasState> state);
    ICanvasState* currentState() const { return m_state.get(); }
    ToolMode currentToolMode() const;
    void cancelCurrentState();

    // Active drawing style & Theme
    const Core::ShapeStyle& activeStyle() const { return m_activeStyle; }
    void setActiveStyle(const Core::ShapeStyle& style) { m_activeStyle = style; }
    void setCanvasPalette(const CanvasPalette& palette);

    // Document & scene synchronization
    void rebuildFromDocument();
    void syncSceneWithDocument();
    bool commitNewShape(const std::shared_ptr<Core::Shape>& shape);
    ShapeGraphicsItem* addShapeItem(const std::shared_ptr<Core::Shape>& shape);
    bool removeShapeItem(const QString& shapeId);
    ShapeGraphicsItem* findShapeItem(const QString& shapeId) const;
    void syncShapeItem(const QString& shapeId);
    void syncSelectedShapeItems();
    void refreshLayerVisibility();

    // Selection & Hit-testing (FR-08)
    std::shared_ptr<Core::Shape> hitTestShape(const QPointF& scenePos) const;
    std::vector<std::shared_ptr<Core::Shape>> shapesInRect(const QRectF& sceneRect) const;
    std::vector<std::shared_ptr<Core::Shape>> selectedShapes() const;
    QStringList selectedShapeIds() const;
    bool hasSelection() const { return !m_selectedIds.isEmpty(); }
    bool isShapeSelected(const QString& shapeId) const { return m_selectedIds.contains(shapeId); }
    void clearSelection();
    void selectShape(const QString& shapeId, bool additive = false);
    void toggleShapeSelection(const QString& shapeId);
    void setSelectedShapeIds(const QStringList& ids);
    QRectF selectionBoundingRect() const;

    // Editing & Transformations (FR-09 .. FR-12, FR-15)
    bool applyTransformToSelection(const Core::Matrix3x3& matrix, const QString& label = "Transform");
    void recordInteractiveTransform(
        const std::vector<std::pair<std::shared_ptr<Core::Shape>, std::shared_ptr<Core::Shape>>>& beforeSnapshots,
        const QString& label);
    int deleteSelectedShapes();
    void applyStyleToSelection(const Core::ShapeStyle& style);
    void moveSelectionToLayer(const QString& layerName);

    // Viewport & overlay helpers
    void resetView();
    double currentZoom() const;
    double pickToleranceInScene() const;
    void invalidateOverlay();
    void emitStatusMessage(const QString& message);
    void notifyDocumentModified();

signals:
    void cursorScenePosChanged(const QPointF& scenePos);
    void zoomChanged(double zoomFactor);
    void shapeCreated(const std::shared_ptr<Core::Shape>& shape);
    void selectionChanged();
    void documentModified();
    void statusMessage(const QString& message);
    void requestToolMode(ToolMode mode);

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void beginPan(const QPoint& screenPos);
    void endPan();
    void syncSelectionVisuals();

    QGraphicsScene* m_scene = nullptr;
    Core::Document* m_document = nullptr;
    Commands::HistoryManager* m_history = nullptr;
    QHash<QString, ShapeGraphicsItem*> m_shapeItems;
    QSet<QString> m_selectedIds;

    std::unique_ptr<ICanvasState> m_state;
    Core::ShapeStyle m_activeStyle;
    CanvasPalette m_palette;

    bool m_isPanning = false;
    bool m_spacePressed = false;
    QPoint m_lastPanPos;
    Qt::CursorShape m_cursorBeforePan = Qt::ArrowCursor;
};
