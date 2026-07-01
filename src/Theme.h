#pragma once

#include <QColor>
#include <QString>

namespace Theme {
inline constexpr const char *Background = "#070B0D";
inline constexpr const char *Panel = "#10171A";
inline constexpr const char *PanelAlt = "#0C1214";
inline constexpr const char *Border = "#29413A";
inline constexpr const char *Text = "#EAF7F0";
inline constexpr const char *Muted = "#93A79B";
inline constexpr const char *Cyan = "#42F2E8";
inline constexpr const char *Green = "#9DFF57";
inline constexpr const char *Yellow = "#F4D35E";
inline constexpr const char *Orange = "#FF9F1C";
inline constexpr const char *Red = "#FF5C6C";
inline constexpr const char *RedStrong = "#FF2E45";
inline constexpr const char *Gray = "#6F7F78";

inline QColor stateColor(const QString &state)
{
    if (state == "NORMAL") {
        return QColor(Green);
    }
    if (state == "LOW_LEVEL" || state == "EMPTY") {
        return QColor(Yellow);
    }
    if (state == "HIGH_LEVEL") {
        return QColor(Orange);
    }
    if (state == "CRITICAL") {
        return QColor(Red);
    }
    if (state == "OVERFLOW_RISK") {
        return QColor(RedStrong);
    }
    if (state == "SENSOR_ERROR") {
        return QColor("#FF7A90");
    }
    return QColor(Cyan);
}

inline QString appStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            background: %1;
            color: %2;
            font-family: "Noto Sans", "Segoe UI", sans-serif;
            font-size: 13px;
        }
        QFrame[panel="true"] {
            background: %3;
            border: 1px solid %4;
            border-radius: 18px;
        }
        QLabel[muted="true"] {
            color: %5;
        }
        QPushButton {
            background: #14211F;
            border: 1px solid #315048;
            border-radius: 10px;
            padding: 8px 12px;
            color: %2;
            font-weight: 700;
        }
        QPushButton:hover {
            background: #19302B;
            border-color: #4D7569;
        }
        QPushButton:pressed {
            background: #156B63;
        }
        QPushButton[accent="true"] {
            background: #0F6F62;
            border-color: #42F2E8;
            color: #E7FFF9;
        }
        QComboBox, QDoubleSpinBox {
            background: #0C1214;
            border: 1px solid #315048;
            border-radius: 9px;
            padding: 6px 9px;
            color: %2;
        }
        QComboBox QAbstractItemView {
            background: #10171A;
            selection-background-color: #156B63;
            border: 1px solid #315048;
        }
        QTextEdit {
            background: #030607;
            border: 1px solid #29413A;
            border-radius: 12px;
            color: #C7F7E7;
            font-family: "JetBrains Mono", "Fira Code", monospace;
            font-size: 11px;
        }
        QScrollBar:vertical {
            background: #070B0D;
            width: 10px;
        }
        QScrollBar::handle:vertical {
            background: #315048;
            border-radius: 5px;
        }
    )").arg(Background, Text, Panel, Border, Muted);
}
}
