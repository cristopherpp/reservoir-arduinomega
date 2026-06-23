#pragma once

#include <QColor>
#include <QString>

namespace Theme {
inline constexpr const char *Background = "#0B1020";
inline constexpr const char *Panel = "#111827";
inline constexpr const char *PanelAlt = "#0F172A";
inline constexpr const char *Border = "#1F2937";
inline constexpr const char *Text = "#F9FAFB";
inline constexpr const char *Muted = "#9CA3AF";
inline constexpr const char *Cyan = "#22D3EE";
inline constexpr const char *Green = "#34D399";
inline constexpr const char *Yellow = "#FBBF24";
inline constexpr const char *Orange = "#FB923C";
inline constexpr const char *Red = "#F87171";
inline constexpr const char *RedStrong = "#EF4444";
inline constexpr const char *Gray = "#64748B";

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
        return QColor("#FB7185");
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
            background: #182235;
            border: 1px solid #263449;
            border-radius: 10px;
            padding: 8px 12px;
            color: %2;
            font-weight: 700;
        }
        QPushButton:hover {
            background: #22304A;
            border-color: #334966;
        }
        QPushButton:pressed {
            background: #0E7490;
        }
        QPushButton[accent="true"] {
            background: #0891B2;
            border-color: #22D3EE;
            color: #ECFEFF;
        }
        QComboBox, QDoubleSpinBox {
            background: #0F172A;
            border: 1px solid #263449;
            border-radius: 9px;
            padding: 6px 9px;
            color: %2;
        }
        QComboBox QAbstractItemView {
            background: #111827;
            selection-background-color: #0E7490;
            border: 1px solid #263449;
        }
        QTextEdit {
            background: #050A14;
            border: 1px solid #1F2937;
            border-radius: 12px;
            color: #BFEAF3;
            font-family: "JetBrains Mono", "Fira Code", monospace;
            font-size: 11px;
        }
        QScrollBar:vertical {
            background: #0B1020;
            width: 10px;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            border-radius: 5px;
        }
    )").arg(Background, Text, Panel, Border, Muted);
}
}
