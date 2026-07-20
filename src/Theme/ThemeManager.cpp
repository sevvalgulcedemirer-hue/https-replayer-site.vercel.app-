#include "ThemeManager.h"

#include "Settings/Settings.h"

#include <QApplication>

ThemeManager::ThemeManager(Settings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    m_accent = QColor(m_settings->accentColor());
    if (!m_accent.isValid())
        m_accent = QColor(0x00, 0xFF, 0x66);
}

void ThemeManager::setAccent(const QColor &color)
{
    if (!color.isValid() || color == m_accent)
        return;

    m_accent = color;
    m_settings->setAccentColor(color.name(QColor::HexRgb).toUpper());
    apply();
    emit accentChanged(color);
}

void ThemeManager::apply()
{
    qApp->setStyleSheet(buildStylesheet());
}

QString ThemeManager::buildStylesheet() const
{
    const QString accent = m_accent.name();
    const QString accentDim = m_accent.darker(140).name();
    const QString bg = backgroundColor().name();
    const QString panel = panelColor().name();
    const QString text = textColor().name();

    // The font stack lists the native UI face of each platform in turn, so the
    // same stylesheet looks native on Windows, macOS and Linux.
    return QStringLiteral(R"(
* {
    font-family: "Segoe UI Variable", "Segoe UI", "SF Pro Text",
                 "Helvetica Neue", "Inter", "Noto Sans", sans-serif;
    font-size: 13px;
    color: %4;
}

QMainWindow, QDialog {
    background-color: %1;
}

QWidget#panel, QWidget#controlBar, QWidget#titleBar, QWidget#sidebar {
    background-color: %2;
    border: none;
}

QWidget#controlBar {
    border-top: 1px solid #1A1A1A;
}

QPushButton, QToolButton {
    background: transparent;
    border: none;
    border-radius: 6px;
    padding: 6px;
    color: %4;
}
QPushButton:hover, QToolButton:hover {
    background-color: rgba(255, 255, 255, 0.08);
}
QPushButton:pressed, QToolButton:pressed {
    background-color: rgba(255, 255, 255, 0.14);
}
QPushButton:checked, QToolButton:checked {
    color: %3;
}

/* Previous/next arrows floating over the video edges. They sit on picture
   content, so they carry their own dim backing instead of relying on the
   panel colour. */
QToolButton#navButton {
    background-color: rgba(0, 0, 0, 0.45);
    border-radius: 26px;
    padding: 0;
}
QToolButton#navButton:hover {
    background-color: rgba(0, 0, 0, 0.70);
}
QToolButton#navButton:pressed {
    background-color: %3;
}

QPushButton#accentButton {
    background-color: %3;
    color: #000000;
    font-weight: 600;
    padding: 8px 18px;
}
QPushButton#accentButton:hover { background-color: %5; }

QSlider::groove:horizontal {
    height: 4px;
    background: #2A2A2A;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background: %3;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    width: 12px;
    height: 12px;
    margin: -4px 0;
    border-radius: 6px;
    background: %3;
}
QSlider::handle:horizontal:hover {
    width: 14px;
    height: 14px;
    margin: -5px 0;
    border-radius: 7px;
}

QListView {
    background-color: %2;
    border: none;
    outline: none;
    padding: 6px;
}
QListView::item {
    padding: 8px 10px;
    border-radius: 6px;
    color: #CCCCCC;
}
QListView::item:hover { background-color: rgba(255, 255, 255, 0.06); }
QListView::item:selected {
    background-color: rgba(255, 255, 255, 0.10);
    color: %3;
}

QComboBox {
    background-color: #161616;
    border: 1px solid #2A2A2A;
    border-radius: 6px;
    padding: 5px 10px;
}
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background-color: %2;
    border: 1px solid #2A2A2A;
    selection-background-color: rgba(255, 255, 255, 0.10);
}

QLineEdit, QSpinBox, QDoubleSpinBox {
    background-color: #161616;
    border: 1px solid #2A2A2A;
    border-radius: 6px;
    padding: 5px 8px;
    selection-background-color: %3;
    selection-color: #000000;
}

QCheckBox::indicator {
    width: 16px; height: 16px;
    border-radius: 4px;
    border: 1px solid #3A3A3A;
    background: #161616;
}
QCheckBox::indicator:checked {
    background-color: %3;
    border-color: %3;
}

QTabWidget::pane { border: none; background: %2; }
QTabBar::tab {
    background: transparent;
    color: #999999;
    padding: 8px 16px;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:selected {
    color: %4;
    border-bottom: 2px solid %3;
}

QMenu {
    background-color: %2;
    border: 1px solid #2A2A2A;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item { padding: 7px 24px; border-radius: 5px; }
QMenu::item:selected { background-color: rgba(255, 255, 255, 0.08); }

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #333333;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover { background: #4A4A4A; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; }

QToolTip {
    background-color: %2;
    color: %4;
    border: 1px solid #2A2A2A;
    padding: 4px 8px;
}

/* Time readouts flank the seek bar; a fixed width stops the slider from
   twitching as the digits change. */
QLabel#timeLabel {
    color: #9A9A9A;
    font-size: 12px;
    min-width: 46px;
}

/* Title-bar back chevron. */
QToolButton#backButton {
    border-radius: 6px;
}

/* Movie Audio Mode tints the volume icon rather than adding another button. */
QToolButton[movieAudio="true"] {
    background-color: rgba(0, 255, 102, 0.16);
}
QLabel#titleLabel { font-weight: 600; }
QLabel#hintLabel { color: #888888; }
)")
        .arg(bg, panel, accent, text, accentDim);
}
