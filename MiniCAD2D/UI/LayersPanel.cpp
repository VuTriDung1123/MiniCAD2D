#include "UI/LayersPanel.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

LayersPanel::LayersPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void LayersPanel::setDocument(Core::Document* document)
{
    m_document = document;
    refresh();
}

void LayersPanel::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    QHBoxLayout* btnRow = new QHBoxLayout();
    m_btnAdd = new QPushButton("+ Layer", this);
    m_btnDelete = new QPushButton("- Delete", this);
    connect(m_btnAdd, &QPushButton::clicked, this, &LayersPanel::onAddLayer);
    connect(m_btnDelete, &QPushButton::clicked, this, &LayersPanel::onDeleteLayer);
    btnRow->addWidget(m_btnAdd);
    btnRow->addWidget(m_btnDelete);
    layout->addLayout(btnRow);

    m_layerTable = new QTableWidget(0, 4, this);
    m_layerTable->setHorizontalHeaderLabels({ "Act", "Name", "Vis", "Lock" });
    m_layerTable->verticalHeader()->setVisible(false);
    m_layerTable->setShowGrid(false);
    m_layerTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_layerTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_layerTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_layerTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_layerTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_layerTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_layerTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    connect(m_layerTable, &QTableWidget::cellClicked, this, &LayersPanel::onRowClicked);
    layout->addWidget(m_layerTable);
}

void LayersPanel::refresh()
{
    m_layerTable->setRowCount(0);
    if (m_document == nullptr)
    {
        return;
    }

    const QString activeName = m_document->activeLayerName();

    for (const Core::Layer& layer : m_document->layers())
    {
        const int row = m_layerTable->rowCount();
        m_layerTable->insertRow(row);

        const QString layerName = layer.name;
        const bool isActive = (layerName == activeName);

        auto* activeItem = new QTableWidgetItem(isActive ? "*" : "");
        activeItem->setTextAlignment(Qt::AlignCenter);
        m_layerTable->setItem(row, 0, activeItem);

        auto* nameItem = new QTableWidgetItem(layerName);
        if (isActive)
        {
            QFont bold = nameItem->font();
            bold.setBold(true);
            nameItem->setFont(bold);
        }
        m_layerTable->setItem(row, 1, nameItem);

        // Visible checkbox
        QWidget* visContainer = new QWidget(m_layerTable);
        QHBoxLayout* visLayout = new QHBoxLayout(visContainer);
        visLayout->setContentsMargins(0, 0, 0, 0);
        visLayout->setAlignment(Qt::AlignCenter);
        QCheckBox* visBox = new QCheckBox(visContainer);
        visBox->setChecked(layer.visible);
        connect(visBox, &QCheckBox::toggled, this, [this, layerName](bool checked) {
            if (m_document != nullptr && m_document->setLayerVisible(layerName, checked))
            {
                emit layersChanged();
            }
        });
        visLayout->addWidget(visBox);
        m_layerTable->setCellWidget(row, 2, visContainer);

        // Lock checkbox
        QWidget* lockContainer = new QWidget(m_layerTable);
        QHBoxLayout* lockLayout = new QHBoxLayout(lockContainer);
        lockLayout->setContentsMargins(0, 0, 0, 0);
        lockLayout->setAlignment(Qt::AlignCenter);
        QCheckBox* lockBox = new QCheckBox(lockContainer);
        lockBox->setChecked(layer.locked);
        connect(lockBox, &QCheckBox::toggled, this, [this, layerName](bool checked) {
            if (m_document != nullptr && m_document->setLayerLocked(layerName, checked))
            {
                emit layersChanged();
            }
        });
        lockLayout->addWidget(lockBox);
        m_layerTable->setCellWidget(row, 3, lockContainer);

        if (isActive)
        {
            m_layerTable->selectRow(row);
        }
    }
}

void LayersPanel::onAddLayer()
{
    if (m_document == nullptr)
    {
        return;
    }

    bool ok = false;
    const QString name = QInputDialog::getText(
                             this,
                             "New Layer",
                             "Layer name:",
                             QLineEdit::Normal,
                             QString("Layer_%1").arg(m_document->layers().size()),
                             &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
    {
        return;
    }

    Core::Layer newLayer;
    newLayer.name = name;
    if (m_document->addLayer(newLayer))
    {
        m_document->setActiveLayerName(name);
        refresh();
        emit layersChanged();
        emit activeLayerChanged(name);
    }
}

void LayersPanel::onDeleteLayer()
{
    if (m_document == nullptr)
    {
        return;
    }

    const int row = m_layerTable->currentRow();
    if (row < 0)
    {
        return;
    }

    QTableWidgetItem* nameItem = m_layerTable->item(row, 1);
    if (nameItem == nullptr)
    {
        return;
    }

    const QString layerName = nameItem->text();
    if (m_document->removeLayer(layerName))
    {
        refresh();
        emit layersChanged();
        emit activeLayerChanged(m_document->activeLayerName());
    }
}

void LayersPanel::onRowClicked(int row, int /*column*/)
{
    if (m_document == nullptr || row < 0)
    {
        return;
    }

    QTableWidgetItem* nameItem = m_layerTable->item(row, 1);
    if (nameItem == nullptr)
    {
        return;
    }

    const QString layerName = nameItem->text();
    if (layerName != m_document->activeLayerName())
    {
        m_document->setActiveLayerName(layerName);
        refresh();
        emit activeLayerChanged(layerName);
    }
}
