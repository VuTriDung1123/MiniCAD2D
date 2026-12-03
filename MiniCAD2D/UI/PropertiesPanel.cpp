#include "UI/PropertiesPanel.h"

#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>

PropertiesPanel::PropertiesPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void PropertiesPanel::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(10);

    m_selectionInfoLabel = new QLabel("Active Drawing Style", this);
    m_selectionInfoLabel->setWordWrap(true);
    mainLayout->addWidget(m_selectionInfoLabel);

    // 1. APPEARANCE / STYLE GROUP
    QGroupBox* styleGroup = new QGroupBox("Appearance", this);
    QFormLayout* styleForm = new QFormLayout(styleGroup);
    styleForm->setContentsMargins(8, 12, 8, 8);
    styleForm->setSpacing(8);

    m_colorButton = new QPushButton("#FFFFFF", styleGroup);
    connect(m_colorButton, &QPushButton::clicked, this, &PropertiesPanel::onPickColor);
    styleForm->addRow("Color:", m_colorButton);

    m_lineweightSpin = new QDoubleSpinBox(styleGroup);
    m_lineweightSpin->setRange(0.5, 20.0);
    m_lineweightSpin->setSingleStep(0.5);
    m_lineweightSpin->setDecimals(1);
    m_lineweightSpin->setValue(1.5);
    connect(m_lineweightSpin, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &PropertiesPanel::onStyleControlChanged);
    styleForm->addRow("Width:", m_lineweightSpin);

    m_linetypeCombo = new QComboBox(styleGroup);
    m_linetypeCombo->addItem("Continuous", static_cast<int>(Core::LineType::Continuous));
    m_linetypeCombo->addItem("Dashed", static_cast<int>(Core::LineType::Dashed));
    connect(m_linetypeCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &PropertiesPanel::onStyleControlChanged);
    styleForm->addRow("Linetype:", m_linetypeCombo);

    m_layerCombo = new QComboBox(styleGroup);
    connect(m_layerCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &PropertiesPanel::onLayerComboChanged);
    styleForm->addRow("Layer:", m_layerCombo);

    mainLayout->addWidget(styleGroup);

    // 2. TRANSFORM GROUP (Matrix3x3 numeric controls for Move, Rotate, Scale)
    m_transformGroup = new QGroupBox("Transform (Selected)", this);
    QVBoxLayout* tfLayout = new QVBoxLayout(m_transformGroup);
    tfLayout->setContentsMargins(8, 12, 8, 8);
    tfLayout->setSpacing(8);

    // Move row
    QHBoxLayout* moveRow = new QHBoxLayout();
    m_moveDxSpin = new QDoubleSpinBox(m_transformGroup);
    m_moveDxSpin->setRange(-100000.0, 100000.0);
    m_moveDxSpin->setPrefix("dX ");
    m_moveDySpin = new QDoubleSpinBox(m_transformGroup);
    m_moveDySpin->setRange(-100000.0, 100000.0);
    m_moveDySpin->setPrefix("dY ");
    QPushButton* btnMove = new QPushButton("Move", m_transformGroup);
    connect(btnMove, &QPushButton::clicked, this, &PropertiesPanel::onApplyMove);
    moveRow->addWidget(m_moveDxSpin);
    moveRow->addWidget(m_moveDySpin);
    tfLayout->addLayout(moveRow);
    tfLayout->addWidget(btnMove);

    // Rotate row
    QHBoxLayout* rotateRow = new QHBoxLayout();
    m_rotateAngleSpin = new QDoubleSpinBox(m_transformGroup);
    m_rotateAngleSpin->setRange(-3600.0, 3600.0);
    m_rotateAngleSpin->setSuffix(" deg");
    m_rotateAngleSpin->setValue(45.0);
    QPushButton* btnRotate = new QPushButton("Rotate", m_transformGroup);
    connect(btnRotate, &QPushButton::clicked, this, &PropertiesPanel::onApplyRotate);
    rotateRow->addWidget(m_rotateAngleSpin);
    rotateRow->addWidget(btnRotate);
    tfLayout->addLayout(rotateRow);

    // Scale row
    QHBoxLayout* scaleRow = new QHBoxLayout();
    m_scaleXSpin = new QDoubleSpinBox(m_transformGroup);
    m_scaleXSpin->setRange(0.05, 100.0);
    m_scaleXSpin->setSingleStep(0.1);
    m_scaleXSpin->setValue(1.5);
    m_scaleXSpin->setPrefix("Sx ");
    m_scaleYSpin = new QDoubleSpinBox(m_transformGroup);
    m_scaleYSpin->setRange(0.05, 100.0);
    m_scaleYSpin->setSingleStep(0.1);
    m_scaleYSpin->setValue(1.5);
    m_scaleYSpin->setPrefix("Sy ");
    QPushButton* btnScale = new QPushButton("Scale", m_transformGroup);
    connect(btnScale, &QPushButton::clicked, this, &PropertiesPanel::onApplyScale);
    scaleRow->addWidget(m_scaleXSpin);
    scaleRow->addWidget(m_scaleYSpin);
    tfLayout->addLayout(scaleRow);
    tfLayout->addWidget(btnScale);

    m_transformGroup->setEnabled(false);
    mainLayout->addWidget(m_transformGroup);
    mainLayout->addStretch();

    updateColorButtonAppearance();
}

void PropertiesPanel::refreshLayers(const Core::Document* document)
{
    m_updatingUI = true;
    const QString prevText = m_layerCombo->currentText();
    m_layerCombo->clear();

    if (document != nullptr)
    {
        for (const Core::Layer& layer : document->layers())
        {
            m_layerCombo->addItem(layer.name);
        }
        const int idx = m_layerCombo->findText(prevText);
        if (idx >= 0)
        {
            m_layerCombo->setCurrentIndex(idx);
        }
        else
        {
            const int activeIdx = m_layerCombo->findText(document->activeLayerName());
            if (activeIdx >= 0)
            {
                m_layerCombo->setCurrentIndex(activeIdx);
            }
        }
    }
    m_updatingUI = false;
}

void PropertiesPanel::syncFromSelection(const std::vector<std::shared_ptr<Core::Shape>>& selectedShapes,
                                        const Core::ShapeStyle& activeStyle,
                                        const QString& activeLayerName)
{
    m_updatingUI = true;

    if (selectedShapes.empty())
    {
        m_selectionInfoLabel->setText("No selection (Active Drawing Style)");
        m_currentColor = activeStyle.color;
        m_lineweightSpin->setValue(activeStyle.lineweight);
        m_linetypeCombo->setCurrentIndex(activeStyle.linetype == Core::LineType::Dashed ? 1 : 0);
        const int idx = m_layerCombo->findText(activeLayerName);
        if (idx >= 0)
        {
            m_layerCombo->setCurrentIndex(idx);
        }
        m_transformGroup->setEnabled(false);
    }
    else
    {
        const auto& first = selectedShapes[0];
        if (selectedShapes.size() == 1)
        {
            m_selectionInfoLabel->setText(
                QString("Selected: %1 (%2)").arg(first->typeName(), first->id()));
        }
        else
        {
            m_selectionInfoLabel->setText(
                QString("Selected: %1 shapes").arg(selectedShapes.size()));
        }

        m_currentColor = first->style().color;
        m_lineweightSpin->setValue(first->style().lineweight);
        m_linetypeCombo->setCurrentIndex(first->style().linetype == Core::LineType::Dashed ? 1 : 0);
        const int idx = m_layerCombo->findText(first->layer());
        if (idx >= 0)
        {
            m_layerCombo->setCurrentIndex(idx);
        }
        m_transformGroup->setEnabled(true);
    }

    updateColorButtonAppearance();
    m_updatingUI = false;
}

void PropertiesPanel::onPickColor()
{
    const QColor chosen = QColorDialog::getColor(m_currentColor, this, "Select Stroke Color");
    if (!chosen.isValid())
    {
        return;
    }
    m_currentColor = chosen;
    updateColorButtonAppearance();
    onStyleControlChanged();
}

void PropertiesPanel::onStyleControlChanged()
{
    if (m_updatingUI)
    {
        return;
    }

    Core::ShapeStyle style;
    style.color = m_currentColor;
    style.lineweight = m_lineweightSpin->value();
    style.linetype = static_cast<Core::LineType>(m_linetypeCombo->currentData().toInt());
    emit styleChanged(style);
}

void PropertiesPanel::onLayerComboChanged(int index)
{
    if (m_updatingUI || index < 0)
    {
        return;
    }
    emit layerAssignmentRequested(m_layerCombo->itemText(index));
}

void PropertiesPanel::onApplyMove()
{
    emit moveRequested(m_moveDxSpin->value(), m_moveDySpin->value());
}

void PropertiesPanel::onApplyRotate()
{
    emit rotateRequested(m_rotateAngleSpin->value());
}

void PropertiesPanel::onApplyScale()
{
    const double sx = m_scaleXSpin->value();
    const double sy = m_scaleYSpin->value();
    if (std::abs(sx) >= 0.05 && std::abs(sy) >= 0.05)
    {
        emit scaleRequested(sx, sy);
    }
}

void PropertiesPanel::updateColorButtonAppearance()
{
    if (m_colorButton == nullptr)
    {
        return;
    }
    const QString hex = m_currentColor.name(QColor::HexRgb).toUpper();
    const QString textColor = m_currentColor.lightness() > 140 ? "#192028" : "#FFFFFF";
    m_colorButton->setText(hex);
    m_colorButton->setStyleSheet(
        QString("QPushButton { background-color: %1; color: %2; border: 1px solid #5C6A79; padding: 4px 8px; border-radius: 3px; }")
            .arg(hex, textColor));
}
