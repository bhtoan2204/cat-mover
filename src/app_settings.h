#pragma once
#include "cat_art.h"
#include <QColor>
#include <QString>
#include <QStringList>

// User preferences for the overlay (size, sound, sign text/font/colours).
// Stored with QSettings so they survive updates.
struct AppSettings {
    int     catSizePercent = 100;      // 40..140
    int     volumePercent  = 90;       // 0..100
    QString customSoundPath;           // empty = bundled meow (WAV, 16-bit PCM only)

    QString signTitle;
    QString signSubtitle;
    QString fontFamily;                // empty = system default
    bool    bold = true;
    bool    italic = false;
    QColor  titleColor, subtitleColor, backgroundColor, accentColor;
    int     corner = 2;                // 0 square, 1 medium, 2 round
    int     preset = 0;                // last chosen preset (informational)

    static QStringList presetNames();
    static AppSettings defaults();
    static AppSettings load();
    void save() const;

    void applyPreset(int index);       // sets the four colours
    CatArt::SignStyle signStyle() const;
    static double cornerRadius(int corner);
};
