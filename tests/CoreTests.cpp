#include "Commands/AddShapeCommand.h"
#include "Commands/DeleteShapeCommand.h"
#include "Commands/HistoryManager.h"
#include "Commands/ModifyStyleCommand.h"
#include "Commands/TransformShapeCommand.h"
#include "Core/Circle.h"
#include "Core/Document.h"
#include "Core/Line.h"
#include "Core/Matrix3x3.h"
#include "Core/Polygon.h"
#include "Core/Rectangle.h"
#include "Core/ShapeFactory.h"
#include "IO/JsonSerializer.h"
#include "IO/ProjectManager.h"

#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>

namespace
{

int g_failures = 0;

void expect(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << "\n";
        ++g_failures;
    }
}

bool approxEqual(double a, double b, double eps = 1e-6)
{
    return std::abs(a - b) <= eps;
}

bool pointApproxEqual(const QPointF& a, const QPointF& b, double eps = 1e-6)
{
    return approxEqual(a.x(), b.x(), eps) && approxEqual(a.y(), b.y(), eps);
}

void testMatrix3x3()
{
    using Core::Matrix3x3;

    // Translation
    const Matrix3x3 t = Matrix3x3::translation(10.0, -5.0);
    expect(pointApproxEqual(t.map(QPointF(2.0, 3.0)), QPointF(12.0, -2.0)), "Matrix translation");

    // 90 deg rotation around origin
    const Matrix3x3 r90 = Matrix3x3::rotation(90.0);
    expect(pointApproxEqual(r90.map(QPointF(1.0, 0.0)), QPointF(0.0, 1.0)), "Matrix rotation 90 deg");

    // Rotation around arbitrary center
    const Matrix3x3 rotCenter = Matrix3x3::rotationAround(QPointF(10.0, 10.0), 90.0);
    expect(pointApproxEqual(rotCenter.map(QPointF(15.0, 10.0)), QPointF(10.0, 15.0)),
           "Matrix rotation around center");

    // Scaling around center
    const Matrix3x3 scaleCenter = Matrix3x3::scalingAround(QPointF(10.0, 20.0), 2.0, 3.0);
    expect(pointApproxEqual(scaleCenter.map(QPointF(15.0, 25.0)), QPointF(20.0, 35.0)),
           "Matrix scaling around center");

    // Inverse
    const Matrix3x3 combined = Matrix3x3::translation(4.0, -8.0) * Matrix3x3::rotation(37.0) * Matrix3x3::scaling(2.5, 0.5);
    const auto inv = combined.inverse();
    expect(inv.has_value(), "Matrix inverse exists");
    if (inv.has_value())
    {
        const QPointF p(13.5, -7.25);
        expect(pointApproxEqual(inv->map(combined.map(p)), p, 1e-5), "Matrix inverse roundtrip");
    }

    // Singular matrix has no inverse
    const Matrix3x3 singular = Matrix3x3::scaling(0.0, 1.0);
    expect(!singular.inverse().has_value(), "Singular matrix returns nullopt");
}

void testShapesAndFactory()
{
    using namespace Core;

    // Line transform + hit-test + JSON roundtrip
    Line line(QPointF(0.0, 0.0), QPointF(10.0, 0.0));
    line.setId("shp_001");
    expect(line.contains(QPointF(5.0, 2.0), 3.0), "Line hit-test inside tolerance");
    expect(!line.contains(QPointF(5.0, 6.0), 3.0), "Line hit-test outside tolerance");
    line.rotate(90.0); // around center (5, 0) -> (5, -5) to (5, 5)
    expect(pointApproxEqual(line.startPoint(), QPointF(5.0, -5.0)), "Line rotate start");
    expect(pointApproxEqual(line.endPoint(), QPointF(5.0, 5.0)), "Line rotate end");

    QString err;
    auto restoredLine = ShapeFactory::createFromJson(line.toJson(), &err);
    expect(restoredLine != nullptr && restoredLine->type() == ShapeType::Line, "Line JSON roundtrip");

    // Rectangle rotated 45 deg preserves width/height and serializes cleanly
    Rectangle rect(QPointF(0.0, 0.0), QPointF(20.0, 10.0));
    rect.rotate(45.0);
    expect(approxEqual(rect.width(), 20.0, 1e-5), "Rotated rectangle width preserved");
    expect(approxEqual(rect.height(), 10.0, 1e-5), "Rotated rectangle height preserved");
    auto restoredRect = ShapeFactory::createFromJson(rect.toJson(), &err);
    expect(restoredRect != nullptr && restoredRect->type() == ShapeType::Rectangle, "Rectangle JSON roundtrip");

    // Circle transform + JSON roundtrip
    Circle circle(QPointF(10.0, 10.0), 5.0);
    circle.scale(2.0, 2.0);
    expect(approxEqual(circle.radius(), 10.0, 1e-5), "Circle scale radius");
    expect(circle.contains(QPointF(20.0, 10.0), 1.0), "Circle outline hit-test");
    auto restoredCircle = ShapeFactory::createFromJson(circle.toJson(), &err);
    expect(restoredCircle != nullptr && restoredCircle->type() == ShapeType::Circle, "Circle JSON roundtrip");

    // Polygon + JSON roundtrip
    Polygon poly({ QPointF(0.0, 0.0), QPointF(10.0, 0.0), QPointF(5.0, 8.66) }, true);
    poly.move(5.0, 5.0);
    expect(pointApproxEqual(poly.points()[0], QPointF(5.0, 5.0)), "Polygon move");
    auto restoredPoly = ShapeFactory::createFromJson(poly.toJson(), &err);
    expect(restoredPoly != nullptr && restoredPoly->type() == ShapeType::Polygon, "Polygon JSON roundtrip");

    // Invalid JSON security/validation checks
    QJsonObject badCircle;
    badCircle["type"] = "Circle";
    badCircle["geometry"] = QJsonObject{ { "cx", 0.0 }, { "cy", 0.0 }, { "radius", -5.0 } };
    expect(ShapeFactory::createFromJson(badCircle, &err) == nullptr, "Reject negative circle radius");

    QJsonObject nanLine;
    nanLine["type"] = "Line";
    nanLine["geometry"] = QJsonObject{
        { "x1", std::numeric_limits<double>::quiet_NaN() },
        { "y1", 0.0 },
        { "x2", 1.0 },
        { "y2", 1.0 }
    };
    expect(ShapeFactory::createFromJson(nanLine, &err) == nullptr, "Reject NaN coordinates");
}

void testDocument()
{
    using namespace Core;

    Document doc;
    expect(doc.layers().size() == 1 && doc.findLayer("0") != nullptr, "Default layer '0' exists");

    auto l1 = std::make_shared<Line>(QPointF(0.0, 0.0), QPointF(10.0, 10.0));
    doc.addShape(l1);
    expect(l1->id() == "shp_001", "Auto-generated ID shp_001");
    expect(doc.shapes().size() == 1, "Document holds added shape");
    expect(doc.isDirty(), "Document marked dirty on add");
    expect(doc.removeShape("shp_001"), "Remove shape by ID");
    expect(doc.shapes().empty(), "Document empty after remove");

    // Layer management & snapshot restore
    Layer custom;
    custom.name = "Walls";
    expect(doc.addLayer(custom), "Add custom layer 'Walls'");
    expect(!doc.addLayer(custom), "Reject duplicate layer name");
    expect(!doc.removeLayer("0"), "Protect default layer '0' from removal");

    auto rect = std::make_shared<Rectangle>(QPointF(0.0, 0.0), QPointF(10.0, 10.0));
    rect->setLayer("Walls");
    doc.addShape(rect);
    expect(doc.setLayerLocked("Walls", true) && doc.isLayerLocked("Walls"), "Lock layer");
    expect(doc.setLayerVisible("Walls", false) && !doc.isLayerVisible("Walls"), "Hide layer");
    expect(doc.removeLayer("Walls"), "Remove custom layer");
    expect(rect->layer() == "0", "Shapes on removed layer reassigned to '0'");

    auto snapshot = rect->clone();
    rect->rotate(33.0);
    rect->scale(2.0, 3.0);
    expect(rect->copyGeometryFrom(*snapshot), "Copy geometry from snapshot");
    expect(approxEqual(rect->width(), 10.0, 1e-6), "Snapshot restore preserves exact width");
}

void testCommandsUndoRedo()
{
    using namespace Core;
    using namespace Commands;

    Document doc;
    HistoryManager history;

    expect(!history.undo(), "Undo on empty stack returns false");
    expect(!history.redo(), "Redo on empty stack returns false");

    auto line = std::make_shared<Line>(QPointF(0.0, 0.0), QPointF(10.0, 0.0));
    line->setId(doc.generateNextShapeId());
    history.executeCommand(std::make_unique<AddShapeCommand>(doc, line));
    expect(doc.shapes().size() == 1 && history.canUndo(), "AddShapeCommand executed");

    // Transform + Undo + Redo
    history.executeCommand(TransformShapeCommand::fromMatrix(
        doc, { line }, Matrix3x3::translation(5.0, 7.0), "Move"));
    expect(pointApproxEqual(line->startPoint(), QPointF(5.0, 7.0)), "TransformShapeCommand move");

    expect(history.undo(), "Undo move");
    expect(pointApproxEqual(line->startPoint(), QPointF(0.0, 0.0)), "Undo move restored original point");
    expect(history.canRedo(), "Redo available after undo");

    // Executing a new command after Undo MUST clear Redo stack (FR-17)
    ModifyStyleCommand::Entry se;
    se.target = line;
    se.oldStyle = line->style();
    se.newStyle = se.oldStyle;
    se.newStyle.color = QColor("#FF0000");
    se.oldLayer = line->layer();
    se.newLayer = line->layer();
    history.executeCommand(std::make_unique<ModifyStyleCommand>(doc, std::vector<ModifyStyleCommand::Entry>{ se }));
    expect(!history.canRedo(), "New command after Undo clears redo stack");
    expect(line->style().color == QColor("#FF0000"), "ModifyStyleCommand applied");

    // Delete + Undo
    history.executeCommand(std::make_unique<DeleteShapeCommand>(doc, std::vector<std::shared_ptr<Shape>>{ line }));
    expect(doc.shapes().empty(), "DeleteShapeCommand removed shape");
    expect(history.undo(), "Undo delete restored shape");
    expect(doc.shapes().size() == 1, "Shape restored after undo delete");
}

void testJsonAndProjectSecurity()
{
    using namespace Core;
    using namespace IO;

    Document doc;
    doc.setName("TestPlan");
    Layer layer;
    layer.name = "Dimensions";
    layer.color = QColor("#00FF00");
    doc.addLayer(layer);

    auto line = std::make_shared<Line>(QPointF(10.0, 20.0), QPointF(150.0, 80.0));
    auto rect = std::make_shared<Rectangle>(QPointF(0.0, 0.0), QPointF(40.0, 30.0));
    rect->rotate(30.0);
    auto circle = std::make_shared<Circle>(QPointF(50.0, 60.0), 25.0);
    auto poly = std::make_shared<Polygon>(std::vector<QPointF>{ { 0, 0 }, { 10, 0 }, { 5, 8 } }, true);
    poly->setLayer("Dimensions");

    doc.addShape(line);
    doc.addShape(rect);
    doc.addShape(circle);
    doc.addShape(poly);

    QTemporaryDir tempDir;
    expect(tempDir.isValid(), "Temporary dir created for IO tests");
    const QString savePath = tempDir.filePath("drawing_test.json");
    QString err;
    expect(JsonSerializer::saveToFile(doc, savePath, &err), "Save document to JSON file");

    Document loaded;
    expect(JsonSerializer::loadFromFile(savePath, loaded, &err), "Load document from JSON file");
    expect(loaded.name() == "TestPlan", "Loaded document name preserved");
    expect(loaded.shapes().size() == 4, "Loaded shape count matches");
    expect(loaded.findLayer("Dimensions") != nullptr, "Loaded custom layer preserved");

    // Malformed JSON rejected safely
    Document badDoc;
    expect(!JsonSerializer::deserializeFromBytes("{not valid json", badDoc, &err), "Reject malformed JSON");
    expect(!JsonSerializer::deserializeFromBytes(R"({"version":"1.0"})", badDoc, &err), "Reject missing shapes");

    // Path traversal & Windows reserved name security checks
    expect(!ProjectManager::isValidEntryName(".."), "Reject '..' name");
    expect(!ProjectManager::isValidEntryName("../escape"), "Reject '../escape'");
    expect(!ProjectManager::isValidEntryName("CON"), "Reject Windows reserved CON");
    expect(!ProjectManager::isValidEntryName("nul.json"), "Reject Windows reserved nul.json");
    expect(!ProjectManager::isValidEntryName("bad*name"), "Reject wildcard char");
    expect(ProjectManager::isValidEntryName("FloorPlan_01"), "Accept valid folder name");

    ProjectManager pm;
    pm.setWorkspaceRoot(tempDir.path());
    expect(!pm.createFolder(tempDir.path(), "../outside", &err), "Block path traversal in createFolder");
    expect(pm.createFolder(tempDir.path(), "SubFolder", &err), "Create valid folder inside workspace");
    expect(!ProjectManager::isPathInsideDirectory(tempDir.path() + "/../outside", tempDir.path()),
           "isPathInsideDirectory blocks parent traversal");
}

void testMemorySafetyAndStress()
{
    using namespace Core;
    using namespace Commands;
    using namespace IO;

    constexpr int kShapeCount = 2000;
    std::vector<std::weak_ptr<Shape>> weakRefs;
    weakRefs.reserve(kShapeCount);

    QElapsedTimer timer;
    timer.start();

    {
        Document doc;
        HistoryManager history;

        // 1. Create 2,000 mixed shapes through Command Pattern
        for (int i = 0; i < kShapeCount; ++i)
        {
            const double x = static_cast<double>((i % 50) * 20);
            const double y = static_cast<double>((i / 50) * 20);
            std::shared_ptr<Shape> shape;
            switch (i % 4)
            {
            case 0:
                shape = std::make_shared<Line>(QPointF(x, y), QPointF(x + 15.0, y + 10.0));
                break;
            case 1:
                shape = std::make_shared<Rectangle>(QPointF(x, y), QPointF(x + 14.0, y + 12.0));
                break;
            case 2:
                shape = std::make_shared<Circle>(QPointF(x + 7.0, y + 7.0), 6.0);
                break;
            default:
                shape = std::make_shared<Polygon>(
                    std::vector<QPointF>{ { x, y }, { x + 12.0, y }, { x + 6.0, y + 10.0 } }, true);
                break;
            }
            shape->setId(doc.generateNextShapeId());
            weakRefs.push_back(shape);
            history.executeCommand(std::make_unique<AddShapeCommand>(doc, shape));
        }

        expect(doc.shapes().size() == kShapeCount, "Stress: 2,000 shapes created");
        const qint64 createMs = timer.restart();

        // 2. Batch Matrix3x3 transform + Undo + Redo on all 2,000 shapes
        history.executeCommand(TransformShapeCommand::fromMatrix(
            doc, doc.shapes(), Matrix3x3::rotation(30.0) * Matrix3x3::translation(5.0, -5.0), "BatchTransform"));
        expect(history.undo(), "Stress: Undo 2,000-shape batch transform");
        expect(history.redo(), "Stress: Redo 2,000-shape batch transform");
        const qint64 transformMs = timer.restart();

        // 3. Serialize & Deserialize all 2,000 shapes
        const QByteArray jsonBytes = JsonSerializer::serializeToBytes(doc);
        Document roundtripDoc;
        QString err;
        expect(JsonSerializer::deserializeFromBytes(jsonBytes, roundtripDoc, &err),
               "Stress: Deserialize 2,000-shape JSON");
        expect(roundtripDoc.shapes().size() == kShapeCount, "Stress: Roundtrip count == 2,000");
        const qint64 jsonMs = timer.restart();

        // 4. Undo all 2,000 additions and clear stacks
        while (history.undo()) {}
        expect(doc.shapes().empty(), "Stress: All shapes removed after full undo");
        history.clear();
        doc.clear();

        std::cout << "[BENCHMARK 2000 shapes] create=" << createMs
                  << "ms | transform+undo+redo=" << transformMs
                  << "ms | json_roundtrip=" << jsonMs << "ms\n";
    }

    // 5. Verify ZERO memory leaks (every weak_ptr must be expired)
    int leaked = 0;
    for (const auto& w : weakRefs)
    {
        if (!w.expired())
        {
            ++leaked;
        }
    }
    expect(leaked == 0, "Memory safety: zero leaked shapes after 2,000 create/transform/undo/clear cycle");
}

} // namespace

int main()
{
    testMatrix3x3();
    testShapesAndFactory();
    testDocument();
    testCommandsUndoRedo();
    testJsonAndProjectSecurity();
    testMemorySafetyAndStress();

    if (g_failures == 0)
    {
        std::cout << "All Core, Commands, IO & Stress/Memory tests PASSED!\n";
        return 0;
    }

    std::cerr << g_failures << " test(s) FAILED.\n";
    return 1;
}
