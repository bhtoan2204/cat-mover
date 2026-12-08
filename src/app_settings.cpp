#include "app_settings.h"
#include <QSettings>
#include <algorithm>

namespace {
struct Preset { const char* name; const char* title; const char* subtitle; const char* bg; const char* accent; };
const Preset kPresets[] = {
    {"Nước xanh",   "#1479C9", "#4A6B80", "#FFFFFF", "#35A7E8"},
    {"Hồng pastel", "#D6336C", "#8A5A70", "#FFFFFF", "#FF7EB6"},
    {"Bạc hà",      "#0F766E", "#3F6F6A", "#F0FDFA", "#2DD4BF"},
    {"Hoàng hôn",   "#C2410C", "#7C4A2D", "#FFF7ED", "#FB923C"},
    {"Tối",         "#7DD3FC", "#CBD5E1", "#1E293B", "#38BDF8"},
};
constexpr int kPresetCount = int(sizeof(kPresets) / sizeof(kPresets[0]));

QColor readColor(QSettings& s, const char* key, const QColor& fallback) {
    const QColor c(s.value(key).toString());
    return c.isValid() ? c : fallback;
}
}  // namespace

QStringList AppSettings::presetNames() {
    QStringList names;
    for (const Preset& p : kPresets) names << QString::fromUtf8(p.name);
    return names;
}

void AppSettings::applyPreset(int index) {
    index = std::clamp(index, 0, kPresetCount - 1);
    const Preset& p = kPresets[index];
    titleColor = QColor(p.title);
    subtitleColor = QColor(p.subtitle);
    backgroundColor = QColor(p.bg);
    accentColor = QColor(p.accent);
    preset = index;
}

AppSettings AppSettings::defaults() {
    AppSettings s;
    s.signTitle = QString::fromUtf8("NGHỈ 5 PHÚT NÀO!");
    s.signSubtitle = QString::fromUtf8("Uống một ngụm nước nhé!");
    s.applyPreset(0);
    return s;
}

double AppSettings::cornerRadius(int corner) {
    static const double radii[] = {0.03, 0.12, 0.22};
    return radii[std::clamp(corner, 0, 2)];
}

CatArt::SignStyle AppSettings::signStyle() const {
    CatArt::SignStyle st;
    st.fontFamily = fontFamily;
    st.bold = bold;
    st.italic = italic;
    st.title = titleColor;
    st.subtitle = subtitleColor;
    st.background = backgroundColor;
    st.accent = accentColor;
    st.radius = cornerRadius(corner);
    return st;
}

AppSettings AppSettings::load() {
    const AppSettings d = defaults();
    QSettings q;
    AppSettings s = d;
    s.catSizePercent = std::clamp(q.value("overlay/sizePercent", d.catSizePercent).toInt(), 40, 140);
    s.volumePercent = std::clamp(q.value("audio/volumePercent", d.volumePercent).toInt(), 0, 100);
    s.customSoundPath = q.value("audio/customSound").toString();
    s.signTitle = q.value("sign/title", d.signTitle).toString();
    s.signSubtitle = q.value("sign/subtitle", d.signSubtitle).toString();
    s.fontFamily = q.value("sign/fontFamily").toString();
    s.bold = q.value("sign/bold", true).toBool();
    s.italic = q.value("sign/italic", false).toBool();
    s.corner = std::clamp(q.value("sign/corner", d.corner).toInt(), 0, 2);
    s.preset = std::clamp(q.value("sign/preset", 0).toInt(), 0, kPresetCount - 1);
    s.titleColor = readColor(q, "sign/titleColor", d.titleColor);
    s.subtitleColor = readColor(q, "sign/subtitleColor", d.subtitleColor);
    s.backgroundColor = readColor(q, "sign/backgroundColor", d.backgroundColor);
    s.accentColor = readColor(q, "sign/accentColor", d.accentColor);
    return s;
}

void AppSettings::save() const {
    QSettings q;
    q.setValue("overlay/sizePercent", catSizePercent);
    q.setValue("audio/volumePercent", volumePercent);
    q.setValue("audio/customSound", customSoundPath);
    q.setValue("sign/title", signTitle);
    q.setValue("sign/subtitle", signSubtitle);
    q.setValue("sign/fontFamily", fontFamily);
    q.setValue("sign/bold", bold);
    q.setValue("sign/italic", italic);
    q.setValue("sign/corner", corner);
    q.setValue("sign/preset", preset);
    q.setValue("sign/titleColor", titleColor.name());
    q.setValue("sign/subtitleColor", subtitleColor.name());
    q.setValue("sign/backgroundColor", backgroundColor.name());
    q.setValue("sign/accentColor", accentColor.name());
    q.sync();
}
