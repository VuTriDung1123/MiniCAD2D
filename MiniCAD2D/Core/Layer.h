#pragma once

#include <QColor>
#include <QJsonObject>
#include <QString>

namespace Core
{

struct Layer
{
    QString name = "0";
    QColor color = QColor("#FFFFFF");
    bool visible = true;
    bool locked = false;

    QJsonObject toJson() const;
    static Layer fromJson(const QJsonObject& obj);
};

} // namespace Core
