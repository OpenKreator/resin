#pragma once

#include <QString>

class ThemeManager
{
public:
    static bool ApplyDarkTheme();
    static bool ApplyTheme(const QString& resourcePath);
};
