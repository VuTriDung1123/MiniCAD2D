#include "IO/JsonSerializer.h"
#include "Core/ShapeFactory.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>

namespace IO
{

namespace
{
void setError(QString* errorOut, const QString& message)
{
    if (errorOut != nullptr)
    {
        *errorOut = message;
    }
}
} // namespace

QByteArray JsonSerializer::serializeToBytes(const Core::Document& document)
{
    QJsonObject metadata;
    metadata["document_name"] = document.name();
    metadata["created_at"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    QJsonArray layersArray;
    for (const Core::Layer& layer : document.layers())
    {
        layersArray.append(layer.toJson());
    }

    QJsonArray shapesArray;
    for (const std::shared_ptr<Core::Shape>& shape : document.shapes())
    {
        if (shape != nullptr)
        {
            shapesArray.append(shape->toJson());
        }
    }

    QJsonObject root;
    root["version"] = kSchemaVersion;
    root["metadata"] = metadata;
    root["layers"] = layersArray;
    root["shapes"] = shapesArray;

    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool JsonSerializer::deserializeFromBytes(const QByteArray& data,
                                          Core::Document& outDocument,
                                          QString* errorOut)
{
    if (data.size() > kMaxFileSizeBytes)
    {
        setError(errorOut, "Drawing file exceeds maximum allowed size (50 MB).");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument jsonDoc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !jsonDoc.isObject())
    {
        setError(errorOut, QString("Invalid JSON format: %1").arg(parseError.errorString()));
        return false;
    }

    const QJsonObject root = jsonDoc.object();
    if (!root.contains("shapes") || !root["shapes"].isArray())
    {
        setError(errorOut, "Missing required 'shapes' array.");
        return false;
    }

    const QJsonArray shapesArray = root["shapes"].toArray();
    if (shapesArray.size() > kMaxShapeCount)
    {
        setError(errorOut, QString("Shape count (%1) exceeds safety limit (%2).")
                               .arg(shapesArray.size())
                               .arg(kMaxShapeCount));
        return false;
    }

    Core::Document tempDoc;
    tempDoc.clear();

    if (root.contains("metadata") && root["metadata"].isObject())
    {
        const QJsonObject meta = root["metadata"].toObject();
        if (meta.contains("document_name") && meta["document_name"].isString() &&
            !meta["document_name"].toString().trimmed().isEmpty())
        {
            tempDoc.setName(meta["document_name"].toString().trimmed());
        }
    }

    if (root.contains("layers") && root["layers"].isArray())
    {
        const QJsonArray layersArray = root["layers"].toArray();
        if (layersArray.size() > kMaxLayerCount)
        {
            setError(errorOut, "Layer count exceeds safety limit.");
            return false;
        }
        for (const QJsonValue& val : layersArray)
        {
            if (!val.isObject())
            {
                continue;
            }
            const Core::Layer parsed = Core::Layer::fromJson(val.toObject());
            if (Core::Layer* existing = tempDoc.findLayer(parsed.name))
            {
                *existing = parsed;
            }
            else
            {
                tempDoc.addLayer(parsed);
            }
        }
    }

    for (int i = 0; i < shapesArray.size(); ++i)
    {
        const QJsonValue& val = shapesArray[i];
        if (!val.isObject())
        {
            setError(errorOut, QString("Shape entry at index %1 is not an object.").arg(i));
            return false;
        }
        QString shapeErr;
        auto shape = Core::ShapeFactory::createFromJson(val.toObject(), &shapeErr);
        if (shape == nullptr)
        {
            setError(errorOut, QString("Invalid shape at index %1: %2").arg(i).arg(shapeErr));
            return false;
        }
        tempDoc.addShape(shape);
    }

    tempDoc.setDirty(false);
    outDocument = std::move(tempDoc);
    return true;
}

bool JsonSerializer::saveToFile(const Core::Document& document,
                                const QString& filePath,
                                QString* errorOut)
{
    if (filePath.trimmed().isEmpty())
    {
        setError(errorOut, "File path is empty.");
        return false;
    }

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        setError(errorOut, QString("Unable to open file for writing: %1").arg(file.errorString()));
        return false;
    }

    const QByteArray bytes = serializeToBytes(document);
    if (file.write(bytes) != bytes.size())
    {
        file.cancelWriting();
        setError(errorOut, QString("Failed to write complete file: %1").arg(file.errorString()));
        return false;
    }

    if (!file.commit())
    {
        setError(errorOut, QString("Failed to finalize file save: %1").arg(file.errorString()));
        return false;
    }

    return true;
}

bool JsonSerializer::loadFromFile(const QString& filePath,
                                  Core::Document& outDocument,
                                  QString* errorOut)
{
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile())
    {
        setError(errorOut, "File does not exist.");
        return false;
    }
    if (info.size() > kMaxFileSizeBytes)
    {
        setError(errorOut, "File exceeds maximum allowed size (50 MB).");
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        setError(errorOut, QString("Unable to open file for reading: %1").arg(file.errorString()));
        return false;
    }

    const QByteArray bytes = file.readAll();
    file.close();

    if (!deserializeFromBytes(bytes, outDocument, errorOut))
    {
        return false;
    }

    outDocument.setFilePath(info.absoluteFilePath());
    if (outDocument.name() == "Drawing_1" && !info.completeBaseName().isEmpty())
    {
        outDocument.setName(info.completeBaseName());
    }
    outDocument.setDirty(false);
    return true;
}

} // namespace IO
