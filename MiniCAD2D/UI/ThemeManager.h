#pragma once

#include <QColor>
#include <QString>

enum class AppTheme
{
    Dark,
    Sakura
};

struct CanvasPalette
{
    QColor background;
    QColor minorGrid;
    QColor majorGrid;
    QColor xAxis;
    QColor yAxis;
    QColor defaultStroke;
};

class ThemeManager
{
public:
    static QString themeName(AppTheme theme);
    static CanvasPalette canvasPalette(AppTheme theme);
    static QString dashboardStyleSheet(AppTheme theme);
    static QString workspaceStyleSheet(AppTheme theme);
};
