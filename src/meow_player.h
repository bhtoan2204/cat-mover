#pragma once
#include <QByteArray>
#include <QObject>
#include <QString>

#ifdef HAVE_QT_MULTIMEDIA
class QSoundEffect;
#endif

// Plays the bundled meow. Backends, in order:
//   QtMultimedia (if built with it) -> Windows PlaySound (winmm, no extra DLLs)
//   -> external player (paplay/pw-play/aplay/afplay) -> system beep.
// Set CAT_MOVER_MUTE=1 to silence it (used by tests).
class MeowPlayer : public QObject {
    Q_OBJECT
public:
    explicit MeowPlayer(QObject* parent = nullptr);
    void play();

private:
    QString m_wavPath;      // extracted copy for external players
    QByteArray m_wavData;   // in-memory copy for PlaySound (must outlive async playback)
#ifdef HAVE_QT_MULTIMEDIA
    QSoundEffect* m_effect = nullptr;
#endif
};
