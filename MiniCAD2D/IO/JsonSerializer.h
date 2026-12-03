#pragma once

#include "Core/Document.h"

#include <QByteArray>
#include <QString>

namespace IO
{

class JsonSerializer
{
public:
    static constexpr const char* kSchemaVersion = "1.0";
    static constexpr qint64 kMaxFileSizeBytes = 50LL * 1024 * 1024; // 50 MB limit
    static constexpr int kMaxShapeCount = 100000;
    static constexpr int kMaxLayerCount = 1000;

    static QByteArray serializeToBytes(const Core::Document& document);
    static bool deserializeFromBytes(const QByteArray& data,
                                     Core::Document& outDocument,
                                     QString* errorOut = nullptr);

    static bool saveToFile(const Core::Document& document,
                           const QString& filePath,
                           QString* errorOut = nullptr);
    static bool loadFromFile(const QString& filePath,
                             Core::Document& outDocument,
                             QString* errorOut = nullptr);
};

} // namespace IO
