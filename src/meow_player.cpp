#include "meow_player.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QtEndian>
#include <algorithm>
#include <cmath>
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
#endif
    configure(90);
}

MeowPlayer::~MeowPlayer() {
    if (!m_tempPath.isEmpty()) QFile::remove(m_tempPath);
}

QByteArray MeowPlayer::scaleWav(const QByteArray& wav, double gain) {
    if (wav.size() < 44 || wav.left(4) != "RIFF" || wav.mid(8, 4) != "WAVE") return {};
    const char* d = wav.constData();
    bool pcm16 = false;
    qint64 dataPos = -1, dataLen = 0;
    qint64 pos = 12;
    while (pos + 8 <= wav.size()) {
        const QByteArray id = wav.mid(int(pos), 4);
        const quint32 len = qFromLittleEndian<quint32>(d + pos + 4);
        const qint64 body = pos + 8;
        if (id == "fmt " && len >= 16 && body + 16 <= wav.size()) {
            const quint16 format = qFromLittleEndian<quint16>(d + body);
            const quint16 bits = qFromLittleEndian<quint16>(d + body + 14);
            pcm16 = (format == 1 && bits == 16);
        } else if (id == "data") {
            dataPos = body;
            dataLen = std::min<qint64>(len, wav.size() - body);
            break;
        }
        pos = body + len + (len & 1);
    }
    if (!pcm16 || dataPos < 0) return {};

    QByteArray out = wav;
    char* o = out.data();
    for (qint64 i = 0; i + 1 < dataLen; i += 2) {
        const qint16 v = qFromLittleEndian<qint16>(d + dataPos + i);
        const double scaled = std::clamp(std::round(v * gain), -32768.0, 32767.0);
        qToLittleEndian<qint16>(static_cast<qint16>(scaled), o + dataPos + i);
    }
    return out;
}

void MeowPlayer::configure(int volumePercent, const QString& customSoundPath) {
    volumePercent = std::clamp(volumePercent, 0, 100);
    if (volumePercent == m_volume && customSoundPath == m_custom) return;
    m_volume = volumePercent;
    m_custom = customSoundPath;

    QByteArray source;
    if (!customSoundPath.isEmpty()) {
        QFile f(customSoundPath);
        if (f.open(QIODevice::ReadOnly)) source = f.readAll();
    }
    QByteArray scaled = scaleWav(source, volumePercent / 100.0);
    if (scaled.isEmpty()) {   // no/invalid custom sound: use the bundled meow
        QFile f(QStringLiteral(":/meow.wav"));
        if (f.open(QIODevice::ReadOnly)) scaled = scaleWav(f.readAll(), volumePercent / 100.0);
    }
    m_data = scaled;
    writeTempFile();
}

void MeowPlayer::writeTempFile() {
#if defined(Q_OS_WIN) && !defined(HAVE_QT_MULTIMEDIA)
    return;   // PlaySound plays straight from memory
#else
    if (!m_tempPath.isEmpty()) QFile::remove(m_tempPath);
    m_tempPath.clear();
    if (m_data.isEmpty()) return;
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString path = QDir(dir).filePath(
        QStringLiteral("cam-meow-%1-%2.wav").arg(QCoreApplication::applicationPid()).arg(++m_generation));
    QFile f(path);
    if (f.open(QIODevice::WriteOnly) && f.write(m_data) == m_data.size()) {
        f.close();
        m_tempPath = path;
    }
#ifdef HAVE_QT_MULTIMEDIA
    if (!m_tempPath.isEmpty()) {
        m_effect->setSource(QUrl::fromLocalFile(m_tempPath));
        m_effect->setVolume(1.0f);
    }
#endif
#endif
}

void MeowPlayer::play() {
    if (qEnvironmentVariableIntValue("CAT_MOVER_MUTE") != 0) return;
    if (m_volume <= 0 || m_data.isEmpty()) return;
#ifdef HAVE_QT_MULTIMEDIA
    m_effect->play();
#elif defined(Q_OS_WIN)
    if (PlaySoundW(reinterpret_cast<LPCWSTR>(m_data.constData()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT)) {
        return;
    }
    QApplication::beep();
#else
    if (!m_tempPath.isEmpty()) {
        for (const char* player : {"paplay", "pw-play", "aplay", "afplay"}) {
            const QString exe = QStandardPaths::findExecutable(QString::fromLatin1(player));
            if (exe.isEmpty()) continue;
            QStringList args;
            if (QString::fromLatin1(player) == QLatin1String("aplay")) args << "-q";
            args << m_tempPath;
            if (QProcess::startDetached(exe, args)) return;
        }
    }
    QApplication::beep();
#endif
}
