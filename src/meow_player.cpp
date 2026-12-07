#include "meow_player.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#ifdef HAVE_QT_MULTIMEDIA
#include <QSoundEffect>
#include <QUrl>
#elif defined(Q_OS_WIN)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

MeowPlayer::MeowPlayer(QObject* parent) : QObject(parent) {
#ifdef HAVE_QT_MULTIMEDIA
    m_effect = new QSoundEffect(this);
    m_effect->setSource(QUrl(QStringLiteral("qrc:/meow.wav")));
    m_effect->setVolume(0.9f);
#elif defined(Q_OS_WIN)
    QFile wav(QStringLiteral(":/meow.wav"));
    if (wav.open(QIODevice::ReadOnly)) m_wavData = wav.readAll();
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
#elif defined(Q_OS_WIN)
    if (!m_wavData.isEmpty() &&
        PlaySoundW(reinterpret_cast<LPCWSTR>(m_wavData.constData()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT)) {
        return;
    }
    QApplication::beep();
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
