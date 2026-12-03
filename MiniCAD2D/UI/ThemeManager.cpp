#include "UI/ThemeManager.h"

QString ThemeManager::themeName(AppTheme theme)
{
    return theme == AppTheme::Sakura ? "Sakura" : "Dark";
}

CanvasPalette ThemeManager::canvasPalette(AppTheme theme)
{
    if (theme == AppTheme::Sakura)
    {
        return CanvasPalette{
            QColor("#F5F3F7"), // Light soft grey-lavender canvas
            QColor("#EAE4EE"), // Minor grid
            QColor("#DDD2E3"), // Major grid
            QColor("#E06B8B"), // X axis (rose)
            QColor("#5BA882"), // Y axis (sage green)
            QColor("#3D2B3D")  // Crisp dark plum default stroke
        };
    }

    return CanvasPalette{
        QColor("#1E2832"), // AutoCAD dark canvas
        QColor("#253240"), // Minor grid
        QColor("#314254"), // Major grid
        QColor("#9E4B4B"), // X axis
        QColor("#4B9E68"), // Y axis
        QColor("#FFFFFF")  // White default stroke
    };
}

QString ThemeManager::dashboardStyleSheet(AppTheme theme)
{
    if (theme == AppTheme::Sakura)
    {
        return R"(
            QWidget#Sidebar {
                background-color: #FCE4EC;
                border-right: 1px solid #F3C4D6;
            }
            QWidget#MainContent {
                background-color: #FFF7FA;
            }
            QLabel { color: #5C3D4E; font-size: 14px; }
            QLabel#Logo { font-size: 20px; font-weight: bold; color: #C2185B; }
            QLabel#PageTitle { font-size: 16px; font-weight: bold; color: #880E4F; }

            QPushButton {
                background-color: #FFFFFF;
                color: #880E4F;
                border: 1px solid #F0A6C2;
                padding: 8px;
                text-align: left;
                border-radius: 6px;
            }
            QPushButton:hover { background-color: #F8BBD0; color: #6A0D3D; }
            QPushButton:pressed { background-color: #F48FB1; color: #FFFFFF; }

            QPushButton#NavButton {
                background-color: transparent;
                border: none;
                color: #6E475B;
                padding: 6px 8px;
            }
            QPushButton#NavButton:checked {
                background-color: #F8BBD0;
                color: #880E4F;
                font-weight: bold;
            }

            QLineEdit {
                background-color: #FFFFFF;
                color: #4A2C3B;
                border: none;
                border-bottom: 2px solid #F0A6C2;
                padding: 5px;
            }
            QLineEdit:focus { border-bottom: 2px solid #E91E63; }

            QTableWidget {
                background-color: #FFFFFF;
                color: #4A2C3B;
                border: 1px solid #F3C4D6;
                border-radius: 6px;
                selection-background-color: #F8BBD0;
                selection-color: #6A0D3D;
            }
            QHeaderView::section {
                background-color: #FCE4EC;
                color: #880E4F;
                padding: 8px;
                border: none;
                text-align: left;
                font-weight: bold;
            }
            QTableWidget::item { border-bottom: 1px solid #FCE4EC; padding: 10px; }
            QTableWidget::item:selected { background-color: #F8BBD0; }
        )";
    }

    return R"(
        QWidget#Sidebar {
            background-color: #222C37;
            border-right: 1px solid #192028;
        }
        QWidget#MainContent {
            background-color: #2D3A48;
        }
        QLabel { color: #D3D8DE; font-size: 14px; }
        QLabel#Logo { font-size: 20px; font-weight: bold; color: #FFFFFF; }
        QLabel#PageTitle { font-size: 16px; font-weight: bold; color: #FFFFFF; }

        QPushButton {
            background-color: transparent;
            color: #FFFFFF;
            border: 1px solid #5C6A79;
            padding: 8px;
            text-align: left;
            border-radius: 4px;
        }
        QPushButton:hover { background-color: #3B4B5C; }
        QPushButton:pressed { background-color: #4A5D72; }

        QPushButton#NavButton {
            border: none;
            color: #D3D8DE;
            padding: 6px 8px;
        }
        QPushButton#NavButton:checked {
            background-color: #3B4B5C;
            color: #FFFFFF;
            font-weight: bold;
        }

        QLineEdit {
            background-color: transparent;
            color: #FFFFFF;
            border: none;
            border-bottom: 1px solid #5C6A79;
            padding: 5px;
        }
        QLineEdit:focus { border-bottom: 1px solid #4DA6FF; }

        QTableWidget {
            background-color: transparent;
            color: #FFFFFF;
            border: none;
            selection-background-color: #3B4B5C;
            selection-color: #FFFFFF;
        }
        QHeaderView::section {
            background-color: #3B4B5C;
            color: #D3D8DE;
            padding: 8px;
            border: none;
            text-align: left;
        }
        QTableWidget::item { border-bottom: 1px solid #3B4B5C; padding: 10px; }
        QTableWidget::item:selected { background-color: #3B4B5C; }
    )";
}

QString ThemeManager::workspaceStyleSheet(AppTheme theme)
{
    if (theme == AppTheme::Sakura)
    {
        return R"(
            QMainWindow { background-color: #FFF0F5; }
            QGraphicsView { background-color: #F5F3F7; border: none; }
            QDockWidget { color: #880E4F; font-weight: bold; }
            QDockWidget::title { background: #FCE4EC; padding: 5px; }
            QToolBar { background-color: #FCE4EC; border-bottom: 1px solid #F3C4D6; spacing: 5px; padding: 4px; }
            QToolBar QToolButton { color: #6A1B4D; padding: 5px 8px; border-radius: 5px; }
            QToolBar QToolButton:hover { background-color: #F8BBD0; }
            QToolBar QToolButton:pressed { background-color: #F48FB1; color: #FFFFFF; }
            QToolBar QToolButton:checked { background-color: #E91E63; color: #FFFFFF; }
            QToolBar QToolButton:disabled { color: #C79EB0; }
            QPlainTextEdit { background-color: #FFFFFF; color: #5C3D4E; border: 1px solid #F3C4D6; font-family: Consolas; font-size: 12px; }
            QLineEdit { background-color: #FFFFFF; color: #4A2C3B; border: 1px solid #F0A6C2; padding: 6px 8px; font-family: Consolas; }
            QTabWidget::pane { border: 1px solid #F3C4D6; background: #FFF7FA; }
            QTabBar::tab { background: #FCE4EC; color: #8C5C73; padding: 8px 12px; }
            QTabBar::tab:selected { background: #FFF7FA; color: #880E4F; font-weight: bold; }
            QGroupBox { color: #880E4F; border: 1px solid #F3C4D6; border-radius: 5px; margin-top: 8px; padding-top: 6px; }
            QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }
            QPushButton { background-color: #F8BBD0; color: #6A0D3D; border: 1px solid #F0A6C2; padding: 5px 8px; border-radius: 4px; }
            QPushButton:hover { background-color: #F48FB1; color: #FFFFFF; }
            QPushButton:disabled { background-color: #F5E6EC; color: #B898A6; border-color: #EAD2DC; }
            QDoubleSpinBox, QComboBox { background-color: #FFFFFF; color: #4A2C3B; border: 1px solid #F0A6C2; padding: 3px 6px; border-radius: 3px; }
            QTableWidget { background-color: #FFFFFF; color: #4A2C3B; border: 1px solid #F3C4D6; selection-background-color: #F8BBD0; }
            QHeaderView::section { background-color: #FCE4EC; color: #880E4F; padding: 4px; border: none; }
            QLabel { color: #5C3D4E; padding: 2px 4px; }
            QStatusBar { background-color: #FCE4EC; color: #6A1B4D; border-top: 1px solid #F3C4D6; }
        )";
    }

    return R"(
        QMainWindow { background-color: #222C37; }
        QGraphicsView { background-color: #1E2832; border: none; }
        QDockWidget { color: #FFFFFF; font-weight: bold; }
        QDockWidget::title { background: #2D3A48; padding: 5px; }
        QToolBar { background-color: #2D3A48; border-bottom: 1px solid #1E2832; spacing: 5px; padding: 4px; }
        QToolBar QToolButton { color: #D3D8DE; padding: 5px 8px; border-radius: 4px; }
        QToolBar QToolButton:hover { background-color: #3B4B5C; }
        QToolBar QToolButton:pressed { background-color: #4A5D72; color: #FFFFFF; }
        QToolBar QToolButton:checked { background-color: #3B7DDD; color: #FFFFFF; }
        QToolBar QToolButton:disabled { color: #677482; }
        QPlainTextEdit { background-color: #192028; color: #A9B7C6; border: 1px solid #3B4B5C; font-family: Consolas; font-size: 12px; }
        QLineEdit { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 6px 8px; font-family: Consolas; }
        QTabWidget::pane { border: 1px solid #3B4B5C; background: #2D3A48; }
        QTabBar::tab { background: #222C37; color: #8C99A6; padding: 8px 12px; }
        QTabBar::tab:selected { background: #2D3A48; color: #FFFFFF; }
        QGroupBox { color: #D3D8DE; border: 1px solid #3B4B5C; border-radius: 4px; margin-top: 8px; padding-top: 6px; }
        QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }
        QPushButton { background-color: #3B4B5C; color: #FFFFFF; border: 1px solid #5C6A79; padding: 5px 8px; border-radius: 3px; }
        QPushButton:hover { background-color: #4A5D72; }
        QPushButton:disabled { background-color: #26313D; color: #6E7B88; border-color: #354352; }
        QDoubleSpinBox, QComboBox { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; padding: 3px 6px; border-radius: 3px; }
        QTableWidget { background-color: #1E2832; color: #FFFFFF; border: 1px solid #3B4B5C; selection-background-color: #3B7DDD; }
        QHeaderView::section { background-color: #222C37; color: #D3D8DE; padding: 4px; border: none; }
        QLabel { color: #D3D8DE; padding: 2px 4px; }
        QStatusBar { background-color: #192028; color: #D3D8DE; border-top: 1px solid #2D3A48; }
    )";
}
