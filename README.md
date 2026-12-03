# Mini CAD 2D

A desktop 2D Computer-Aided Design (CAD) application built with **C++17** and **Qt 6 (Widgets + Graphics View Framework)**.  
Designed around clean Object-Oriented Programming, classic Design Patterns (**Factory**, **State**, **Command**), **3×3 Homogeneous Affine Matrix Transformations**, smart-pointer memory safety, and structured **JSON v1.0** serialization.

---

## Features

| Category | Capabilities |
| :--- | :--- |
| **Project Dashboard** | Local workspace folder browser, Recent Drawings (`QSettings`), live search filter, `New Drawing`, `Open / Import...`, `New Folder` (with Path Traversal & reserved-name validation). |
| **Drawing Tools** | `Line`, `Rectangle`, `Circle`, `Polygon` with real-time rubber-band previews and screen-space dimension HUDs (`L`, `W × H`, `R`, vertex count). |
| **Editing & Selection** | Zoom-adaptive hit-testing, multi-selection (`Ctrl`/`Shift` click & rubber-band marquee box), interactive Bounding Box handles (4 corner Scale handles + top Rotate handle with `Shift` 15° snap), direct Move drag, dedicated `Move`/`Rotate`/`Scale` tools, and `Delete`. |
| **Viewport (60 FPS)** | Smooth Zoom-to-cursor (`5%`–`5000%`), Pan (`Middle Mouse` or `Space + Left Drag`), batched adaptive major/minor Grid, OXY origin axes, live `(X, Y)` coordinates, and `QGraphicsScene::BspTreeIndex`. |
| **Inspector Panels** | **Properties** (stroke color, width, `Continuous`/`Dashed` linetype, layer assignment, numeric Move/Rotate/Scale) and **Layers** (create/delete layers, active layer, visibility toggle, lock toggle). |
| **Command Line** | Interactive console log + allowlist CAD command parser (`L`/`LINE`, `R`/`RECT`, `C`/`CIRCLE`, `P`/`POLYGON`, `M`/`MOVE`, `RO`/`ROTATE`, `SC`/`SCALE`, `DEL`, `U`/`UNDO`, `REDO`, `SAVE`, `OPEN`, `Z`/`RESET`, `HELP`). |
| **Undo / Redo** | Unlimited Undo/Redo via Command Pattern (`Ctrl+Z`, `Ctrl+Y`, `Ctrl+Shift+Z`) using zero-drift geometry snapshots. |
| **Persistence** | Crash-safe atomic `QSaveFile` JSON v1.0 Save/Save As/Open (`Ctrl+S`, `Ctrl+Shift+S`, `Ctrl+O`) with unsaved-changes prompt and strict schema/bounds validation. |
| **Themes** | Instant **Dark Theme** (default) ↔ **Sakura Kawaii Theme** switcher across Dashboard, Workspace, and Canvas. |

---

## Architecture & Design Patterns

```text
MiniCAD2D/
├── Core/               # Pure geometry & math (Matrix3x3, Shape, Line, Rectangle, Circle, Polygon, ShapeFactory, Layer, Document)
├── Commands/           # Command Pattern (ICommand, HistoryManager, AddShape, DeleteShape, TransformShape, ModifyStyle)
├── IO/                 # JSON Schema v1.0 & workspace security (JsonSerializer, ProjectManager)
├── UI/                 # Qt 6 UI (MainWindow, Dashboard, Workspace, CadCanvasView, ShapeGraphicsItem, PropertiesPanel, LayersPanel, ThemeManager)
│   └── States/         # State Pattern (ICanvasState, SelectState, TransformState, DrawLine/Rect/Circle/Polygon)
└── main.cpp
tests/
└── CoreTests.cpp       # Unit, security, 2,000-shape stress benchmark & zero-leak weak_ptr tests
```

### Applied Design Patterns
1. **OOP Polymorphism (`Core::Shape`)**: Abstract base class defining `draw()`, `boundingRect()`, `contains()`, `transform(const Matrix3x3&)`, `clone()`, `copyGeometryFrom()`, and `toJson()`. All shapes are owned through `std::shared_ptr<Core::Shape>`.
2. **Factory Method (`Core::ShapeFactory`)**: Instantiates shapes from `ShapeType` or validated JSON objects (`createFromJson`), allowing new primitives (e.g. `Ellipse`, `Arc`) to be added cleanly.
3. **State Pattern (`ICanvasState`)**: Encapsulates mouse/keyboard interaction and overlay rendering per active tool, keeping `CadCanvasView` free of monolithic branching.
4. **Command Pattern (`Commands::ICommand` + `HistoryManager`)**: Wraps all document mutations into `std::unique_ptr<ICommand>` objects managed by `m_undoStack` and `m_redoStack`.
5. **2D Homogeneous Matrix Math (`Core::Matrix3x3`)**: Implements $3 \times 3$ affine transforms $T(d_x, d_y)$, $R(\theta)$, $S(s_x, s_y)$, pivot-centered transforms $T(c) \cdot M \cdot T(-c)$, determinant, and checked `inverse()`.

---

## JSON Schema (v1.0)

```json
{
  "version": "1.0",
  "metadata": {
    "document_name": "Drawing_1",
    "created_at": "2026-12-03T15:00:00Z"
  },
  "layers": [
    { "name": "0", "color": "#FFFFFF", "visible": true, "locked": false }
  ],
  "shapes": [
    {
      "id": "shp_001",
      "type": "Line",
      "layer": "0",
      "style": { "color": "#FFFFFF", "lineweight": 1.5, "linetype": "Continuous" },
      "geometry": { "x1": 10.0, "y1": 20.0, "x2": 150.0, "y2": 80.0 }
    }
  ]
}
```

---

## Keyboard Shortcuts & Commands

| Shortcut | Action |
| :--- | :--- |
| `Mouse Wheel` | Zoom-to-cursor |
| `Middle Drag` or `Space + Left Drag` | Pan viewport |
| `Esc` | Cancel active drawing/drag or clear selection |
| `Delete` | Delete selected shape(s) |
| `Ctrl + Z` | Undo |
| `Ctrl + Y` / `Ctrl + Shift + Z` | Redo |
| `Ctrl + S` / `Ctrl + Shift + S` | Save / Save As |
| `Ctrl + O` | Open JSON drawing |

---

## Build Instructions

### Option A: CMake + Qt 6 (MinGW or MSVC)
```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="D:/Qt/6.11.2/mingw_64" -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### Option B: Visual Studio 2022 (`.sln`)
1. Install **Visual Studio 2022** with the **Qt VS Tools** extension and a Qt 6 MSVC 64-bit kit.
2. Open `MiniCAD2D.sln`, assign your Qt 6 installation in *Project Properties → Qt Project Settings → Qt Installation*.
3. Build `Debug|x64` or `Release|x64`.
