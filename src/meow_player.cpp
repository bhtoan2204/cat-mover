#include "meow_player.h"
#include <QApplication>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QDir>
#ifdef HAVE_QT_MULTIMEDIA
#include <QSoundEffect>
#include <QUrl>
#endif

MeowPlayer::MeowPlayer(QObject* parent) : QObject(parent) {
#ifdef HAVE_QT_MULTIMEDIA
    m_effect = new QSoundEffect(this);
    m_effect->setSource(QUrl(QStringLiteral("qrc:/meow.wav")));
    m_effect->setVolume(0.9f);
#else
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    m_wavPath = QDir(dir).filePath(QStringLiteral("cat-mover-meow.wav"));
    QFile::remove(m_wavPath);
    if (!QFile::copy(QStringLiteral(":/meow.wav"), m_wavPath)) m_wavPath.clear();
#endif
}

void MeowPlayer::play() {
    if (qEnvironmentVariableIntValue("CAT_MOVER_MUTE") != 0) return;
#ifdef HAVE_QT_MULTIMEDIA
    m_effect->play();
#else
    if (!m_wavPath.isEmpty()) {
        for (const char* player : {"paplay", "pw-play", "aplay", "afplay"}) {
            const QString exe = QStandardPaths::findExecutable(QString::fromLatin1(player));
            if (exe.isEmpty()) continue;
            QStringList args;
            if (QString::fromLatin1(player) == QLatin1String("aplay")) args << "-q";
            args << m_wavPath;
            if (QProcess::startDetached(exe, args)) return;
        }
    }
    QApplication::beep();
#endif
}
