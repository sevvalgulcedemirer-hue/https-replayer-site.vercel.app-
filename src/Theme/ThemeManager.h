#pragma once

#include <QColor>
#include <QObject>

class Settings;

/**
 * ThemeManager generates the application-wide stylesheet from the design
 * spec (background #050505, panels #0D0D0D, text #FFFFFF) and a
 * user-selectable accent color (default #00FF66). Accent changes apply
 * instantly across the whole UI.
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    explicit ThemeManager(Settings *settings, QObject *parent = nullptr);

    QColor accent() const { return m_accent; }

    static QColor backgroundColor() { return QColor(0x05, 0x05, 0x05); }
    static QColor panelColor()      { return QColor(0x0D, 0x0D, 0x0D); }
    static QColor textColor()       { return QColor(0xFF, 0xFF, 0xFF); }

public slots:
    /** Applies (or re-applies) the stylesheet to the whole application. */
    void apply();
    void setAccent(const QColor &color);

signals:
    void accentChanged(const QColor &color);

private:
    QString buildStylesheet() const;

    Settings *m_settings = nullptr;
    QColor m_accent;
};
