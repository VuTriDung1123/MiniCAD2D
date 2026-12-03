#pragma once

#include <QString>
#include <QWidget>

class QLineEdit;
class QPushButton;
class QTableWidget;

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(QWidget* parent = nullptr);

signals:
    void requestNewDrawing();

private slots:
    void filterFiles(const QString& keyword);

private:
    void setupUI();
    void setupDarkTheme();
    void addFileRow(const QString& fileType,
                    const QString& name,
                    const QString& dateModified,
                    const QString& size,
                    const QString& owner,
                    const QString& shared);

    QPushButton* m_btnNewDrawing = nullptr;
    QPushButton* m_btnUpload = nullptr;
    QPushButton* m_btnNewFolder = nullptr;
    QLineEdit* m_searchBox = nullptr;
    QTableWidget* m_fileTable = nullptr;
};
