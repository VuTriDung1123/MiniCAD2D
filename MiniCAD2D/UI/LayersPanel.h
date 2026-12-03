#pragma once

#include "Core/Document.h"

#include <QString>
#include <QWidget>

class QPushButton;
class QTableWidget;

class LayersPanel : public QWidget
{
    Q_OBJECT

public:
    explicit LayersPanel(QWidget* parent = nullptr);

    void setDocument(Core::Document* document);
    void refresh();

signals:
    void layersChanged();
    void activeLayerChanged(const QString& layerName);

private slots:
    void onAddLayer();
    void onDeleteLayer();
    void onRowClicked(int row, int column);

private:
    void setupUI();

    Core::Document* m_document = nullptr;
    QTableWidget* m_layerTable = nullptr;
    QPushButton* m_btnAdd = nullptr;
    QPushButton* m_btnDelete = nullptr;
};
