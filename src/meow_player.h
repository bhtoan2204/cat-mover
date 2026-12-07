#pragma once
#include <QObject>
#include <QString>

#ifdef HAVE_QT_MULTIMEDIA
class QSoundEffect;
#endif

// Plays the bundled meow. Uses QtMultimedia when available, otherwise an
// external player (paplay/pw-play/aplay/afplay), otherwise the system beep.
// Set CAT_MOVER_MUTE=1 to silence it (used by tests).
class MeowPlayer : public QObject {
    Q_OBJECT
public:
    explicit MeowPlayer(QObject* parent = nullptr);
    void play();

private:
    QString m_wavPath;  // extracted copy for external players
#ifdef HAVE_QT_MULTIMEDIA
    QSoundEffect* m_effect = nullptr;
#endif
};
