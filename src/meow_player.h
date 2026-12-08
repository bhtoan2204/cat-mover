#pragma once
#include <QByteArray>
#include <QObject>
#include <QString>

#ifdef HAVE_QT_MULTIMEDIA
class QSoundEffect;
#endif

// Plays the meow (bundled, or a user-supplied 16-bit PCM WAV) at a chosen volume.
// The volume is applied to the samples themselves, so every backend honours it:
//   QtMultimedia (if built with it) / Windows PlaySound / external player / beep.
// Set CAT_MOVER_MUTE=1 to silence it (used by tests).
class MeowPlayer : public QObject {
    Q_OBJECT
public:
    explicit MeowPlayer(QObject* parent = nullptr);
    ~MeowPlayer() override;

    // volumePercent 0..100; customSoundPath empty (or invalid) = bundled meow.
    void configure(int volumePercent, const QString& customSoundPath = QString());
    void play();

    // Returns a copy of a 16-bit PCM WAV with every sample multiplied by gain
    // (clipped), or an empty array if the data is not 16-bit PCM WAV.
    static QByteArray scaleWav(const QByteArray& wav, double gain);

private:
    void writeTempFile();

    QByteArray m_data;        // WAV bytes with the volume applied
    QString m_tempPath;       // copy on disk for backends that need a file
    int m_generation = 0;
    int m_volume = -1;
    QString m_custom;
#ifdef HAVE_QT_MULTIMEDIA
    QSoundEffect* m_effect = nullptr;
#endif
};
