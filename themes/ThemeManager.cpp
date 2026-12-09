#include "thememanager.h"

#include <QApplication>
#include <QFile>
#include <QDebug>

bool ThemeManager::ApplyDarkTheme()
{
    return ApplyTheme(":/themes/dark_theme.qss");
}

bool ThemeManager::ApplyTheme(const QString& resourcePath)
{
    QFile file(resourcePath);

    if (!file.open(QFile::ReadOnly | QFile::Text))
    {
        qWarning() << "Could not load theme:" << resourcePath;
        return false;
    }

    const QString styleSheet =
        QString::fromUtf8(file.readAll());

    qApp->setStyleSheet(styleSheet);

    qDebug() << "Applied theme:" << resourcePath;

    return true;
}
