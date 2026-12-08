#pragma once

#include <QString>

inline QString nodeWidgetStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            background: transparent;
            color: rgb(220, 220, 220);
        }
        QDoubleSpinBox QLineEdit {
            background: rgb(75, 75, 75);
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 0px 5px;
            selection-background-color: rgb(0, 213, 162, 0);
            selection-color: rgb(20, 20, 20);
        }
        QDoubleSpinBox:hover, QLineEdit:hover {
            background: rgb(75, 75, 75);
        }
        QDoubleSpinBox:focus, QLineEdit:focus {
            background: rgb(30, 30, 30);
        }

        QLabel {
            background: transparent;
            padding: 1px 6px;
            color: rgb(180, 180, 180);
        }
    )");
}