#pragma once
#include "app_settings.h"
#include <QDialog>

class MeowPlayer;
class QCheckBox;
class QScrollArea;
class QComboBox;
class QFontComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class SignPreview;

// Customisation window: overlay size, sound, sign text/font/colours/style.
// Every change is saved immediately (and applies to the next alarm).
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

    // Validates a 16-bit PCM WAV and stores a copy in the app data folder.
    // Returns the stored path, or an empty string (with a warning) on failure.
    static QString importSound(QWidget* parent, const QString& path);

signals:
    void previewRequested();   // "show it on screen" button

private:
    void applyToControls();
    void changed();            // controls -> m_cfg -> save + refresh preview
    void pickColor(QColor AppSettings::*member, const QString& title);
    void refreshSwatches();

    AppSettings m_cfg;
    bool m_loading = false;

    SignPreview* m_preview = nullptr;
    QLineEdit* m_titleEdit = nullptr;
    QLineEdit* m_subtitleEdit = nullptr;
    QFontComboBox* m_fontBox = nullptr;
    QCheckBox* m_boldCheck = nullptr;
    QCheckBox* m_italicCheck = nullptr;
    QComboBox* m_presetBox = nullptr;
    QComboBox* m_cornerBox = nullptr;
    QPushButton* m_titleColorBtn = nullptr;
    QPushButton* m_subtitleColorBtn = nullptr;
    QPushButton* m_backgroundColorBtn = nullptr;
    QPushButton* m_accentColorBtn = nullptr;
    QSlider* m_sizeSlider = nullptr;
    QLabel* m_sizeLabel = nullptr;
    QSlider* m_volumeSlider = nullptr;
    QLabel* m_volumeLabel = nullptr;
    QLineEdit* m_soundEdit = nullptr;
    MeowPlayer* m_player = nullptr;
};
