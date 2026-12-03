#pragma once

#include "Core/Document.h"
#include "Core/Shape.h"

#include <QColor>
#include <QString>
#include <QWidget>
#include <memory>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QPushButton;

class PropertiesPanel : public QWidget
{
    Q_OBJECT

public:
    explicit PropertiesPanel(QWidget* parent = nullptr);

    void refreshLayers(const Core::Document* document);
    void syncFromSelection(const std::vector<std::shared_ptr<Core::Shape>>& selectedShapes,
                           const Core::ShapeStyle& activeStyle,
                           const QString& activeLayerName);

signals:
    void styleChanged(const Core::ShapeStyle& style);
    void layerAssignmentRequested(const QString& layerName);
    void moveRequested(double dx, double dy);
    void rotateRequested(double angleDegrees);
    void scaleRequested(double sx, double sy);

private slots:
    void onPickColor();
    void onStyleControlChanged();
    void onLayerComboChanged(int index);
    void onApplyMove();
    void onApplyRotate();
    void onApplyScale();

private:
    void setupUI();
    void updateColorButtonAppearance();

    bool m_updatingUI = false;
    QColor m_currentColor = QColor("#FFFFFF");

    QLabel* m_selectionInfoLabel = nullptr;
    QPushButton* m_colorButton = nullptr;
    QDoubleSpinBox* m_lineweightSpin = nullptr;
    QComboBox* m_linetypeCombo = nullptr;
    QComboBox* m_layerCombo = nullptr;

    QGroupBox* m_transformGroup = nullptr;
    QDoubleSpinBox* m_moveDxSpin = nullptr;
    QDoubleSpinBox* m_moveDySpin = nullptr;
    QDoubleSpinBox* m_rotateAngleSpin = nullptr;
    QDoubleSpinBox* m_scaleXSpin = nullptr;
    QDoubleSpinBox* m_scaleYSpin = nullptr;
};
