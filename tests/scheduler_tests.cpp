#include "scheduler_window.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtEndian>
#include "app_settings.h"
#include "meow_player.h"
#include <QDateTime>
#include <QFile>
#include <QLineEdit>
#include <QFontComboBox>
#include <QScrollArea>
#include <QScreen>
#include <QGuiApplication>
#include "settings_dialog.h"
#include <QMetaObject>
#include <QStandardPaths>
#include <QUrl>
#include <QPushButton>
#include <QTabWidget>
#include <QTimeEdit>
#include <QMovie>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {
void writeAlarm(const QDateTime& dateTime, bool repeatDaily, const QString& mediaPath = QString()) {
    QSettings settings;
    settings.beginWriteArray("alarms", 1);
    settings.setArrayIndex(0);
    settings.setValue("dateTime", dateTime);
    settings.setValue("mediaPath", mediaPath);
    settings.setValue("repeatDaily", repeatDaily);
    settings.endArray();
    settings.sync();
}
}

class SchedulerTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void embeddedMovieIsValid();
    void overdueOneShotTriggersAndIsRemoved();
    void overdueOneShotUsesConfiguredMediaName();
    void overdueDailyAlarmTriggersOnceAndMovesToFuture();
    void countdownAlarmIsStoredAsAbsoluteTimeWithSound();
    void meowResourceIsPresent();
    void importedGifIsCopiedIntoAppData();
    void volumeScalesWavSamples();
    void settingsRoundTrip();
    void downloadsGifFromWebLink();
    void settingsDialogFitsScreenAndFontIsChoosable();

private:
    QTemporaryDir m_settingsDirectory;
};

void SchedulerTests::initTestCase() {
    QVERIFY(m_settingsDirectory.isValid());
    QCoreApplication::setOrganizationName("Cat Mover Tests");
    QCoreApplication::setApplicationName("Scheduler Tests");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(
        QSettings::IniFormat, QSettings::UserScope, m_settingsDirectory.path());
}

void SchedulerTests::init() {
    QSettings settings;
    settings.clear();
    settings.sync();
}

void SchedulerTests::embeddedMovieIsValid() {
    QMovie movie(":/cat.gif");
    QVERIFY2(movie.isValid(), "The embedded cat GIF must be readable by QMovie");
}

void SchedulerTests::overdueOneShotTriggersAndIsRemoved() {
    writeAlarm(QDateTime::currentDateTime().addSecs(-60), false);

    SchedulerWindow window;
    QSignalSpy triggered(&window, &SchedulerWindow::alarmTriggered);
    QVERIFY(QMetaObject::invokeMethod(&window, "checkAlarms", Qt::DirectConnection));
    QCOMPARE(triggered.count(), 1);

    QSettings settings;
    QCOMPARE(settings.beginReadArray("alarms"), 0);
    settings.endArray();
}

void SchedulerTests::overdueOneShotUsesConfiguredMediaName() {
    const QString mediaPath = m_settingsDirectory.path() + "/wake-up.gif";
    QFile mediaFile(mediaPath);
    QVERIFY(mediaFile.open(QIODevice::WriteOnly));
    mediaFile.write("not really a gif, but enough to test the scheduler path");
    mediaFile.close();

    writeAlarm(QDateTime::currentDateTime().addSecs(-60), false, mediaPath);

    SchedulerWindow window;
    QSignalSpy triggered(&window, &SchedulerWindow::alarmTriggered);
    QVERIFY(QMetaObject::invokeMethod(&window, "checkAlarms", Qt::DirectConnection));
    QCOMPARE(triggered.count(), 1);
    QCOMPARE(triggered.takeFirst().at(0).toString(), QStringLiteral("Đến giờ: wake-up.gif"));
}

void SchedulerTests::overdueDailyAlarmTriggersOnceAndMovesToFuture() {
    const QDateTime beforeCheck = QDateTime::currentDateTime();
    writeAlarm(beforeCheck.addDays(-3).addSecs(-60), true);

    SchedulerWindow window;
    QSignalSpy triggered(&window, &SchedulerWindow::alarmTriggered);
    QVERIFY(QMetaObject::invokeMethod(&window, "checkAlarms", Qt::DirectConnection));
    QCOMPARE(triggered.count(), 1);

    QSettings settings;
    QCOMPARE(settings.beginReadArray("alarms"), 1);
    settings.setArrayIndex(0);
    const QDateTime nextOccurrence = settings.value("dateTime").toDateTime();
    const bool repeatDaily = settings.value("repeatDaily").toBool();
    settings.endArray();

    QVERIFY(nextOccurrence > QDateTime::currentDateTime());
    QVERIFY(nextOccurrence <= beforeCheck.addDays(1));
    QVERIFY(repeatDaily);
}

void SchedulerTests::countdownAlarmIsStoredAsAbsoluteTimeWithSound() {
    const QDateTime before = QDateTime::currentDateTime();
    {
        SchedulerWindow window;
        auto* tabs = window.findChild<QTabWidget*>();
        auto* duration = window.findChild<QTimeEdit*>();
        QVERIFY(tabs && duration);
        tabs->setCurrentIndex(1);
        duration->setTime(QTime(0, 10, 0));
        const auto buttons = window.findChildren<QPushButton*>();
        QPushButton* add = nullptr;
        for (auto* b : buttons) if (b->text().contains("Thêm")) add = b;
        QVERIFY(add);
        add->click();
    }
    QSettings settings;
    QCOMPARE(settings.beginReadArray("alarms"), 1);
    settings.setArrayIndex(0);
    const QDateTime when = settings.value("dateTime").toDateTime();
    QVERIFY(when >= before.addSecs(600));
    QVERIFY(when <= QDateTime::currentDateTime().addSecs(601));
    QVERIFY(!settings.value("repeatDaily").toBool());
    QVERIFY(settings.value("sound").toBool());
    settings.endArray();
}

void SchedulerTests::meowResourceIsPresent() {
    QFile meow(":/meow.wav");
    QVERIFY(meow.open(QIODevice::ReadOnly));
    QVERIFY(meow.size() > 1000);
}

void SchedulerTests::importedGifIsCopiedIntoAppData() {
    QStandardPaths::setTestModeEnabled(true);
    const QString original = m_settingsDirectory.path() + "/my-cat.gif";
    QVERIFY(QFile::copy(":/cat.gif", original));
    QFile(original).setPermissions(QFile::ReadOwner | QFile::WriteOwner);

    SchedulerWindow window;
    QVERIFY(window.importMedia(original));

    QLineEdit* mediaEdit = nullptr;
    for (auto* e : window.findChildren<QLineEdit*>()) if (e->placeholderText().startsWith("Mèo")) mediaEdit = e;
    QVERIFY(mediaEdit);
    const QString copy = mediaEdit->text();
    QVERIFY(copy != original);
    QVERIFY(copy.endsWith("_my-cat.gif"));
    QVERIFY(QFile::exists(copy));
    QVERIFY(QMovie(copy).isValid());

    QVERIFY(QFile::remove(original));      // the alarm must survive deleting the source
    QVERIFY(QFile::exists(copy));
    QStandardPaths::setTestModeEnabled(false);
}

void SchedulerTests::volumeScalesWavSamples() {
    // minimal 16-bit mono PCM WAV with 3 samples
    QByteArray wav("RIFF\0\0\0\0WAVEfmt ", 16);
    auto le32 = [](quint32 v) { QByteArray b(4, 0); qToLittleEndian<quint32>(v, b.data()); return b; };
    auto le16 = [](quint16 v) { QByteArray b(2, 0); qToLittleEndian<quint16>(v, b.data()); return b; };
    wav += le32(16) + le16(1) + le16(1) + le32(8000) + le32(16000) + le16(2) + le16(16);
    wav += "data" + le32(6) + le16(1000) + le16(quint16(-2000)) + le16(30000);

    const QByteArray same = MeowPlayer::scaleWav(wav, 1.0);
    QCOMPARE(same, wav);

    const QByteArray half = MeowPlayer::scaleWav(wav, 0.5);
    QVERIFY(!half.isEmpty());
    const char* d = half.constData() + half.size() - 6;
    QCOMPARE(qFromLittleEndian<qint16>(d), qint16(500));
    QCOMPARE(qFromLittleEndian<qint16>(d + 2), qint16(-1000));
    QCOMPARE(qFromLittleEndian<qint16>(d + 4), qint16(15000));

    const QByteArray loud = MeowPlayer::scaleWav(wav, 4.0);   // 30000 * 4 must clip, not wrap
    QCOMPARE(qFromLittleEndian<qint16>(loud.constData() + loud.size() - 2), qint16(32767));

    QVERIFY(MeowPlayer::scaleWav("not a wav file at all, just text........................", 1.0).isEmpty());

    QFile bundled(":/meow.wav");   // the shipped sound must be scalable too
    QVERIFY(bundled.open(QIODevice::ReadOnly));
    QVERIFY(!MeowPlayer::scaleWav(bundled.readAll(), 0.3).isEmpty());
}

void SchedulerTests::settingsRoundTrip() {
    AppSettings s = AppSettings::defaults();
    QCOMPARE(s.signTitle, QString::fromUtf8("NGHỈ 5 PHÚT NÀO!"));
    s.catSizePercent = 65;
    s.volumePercent = 30;
    s.fontFamily = "DejaVu Serif";
    s.bold = false;
    s.corner = 0;
    s.signTitle = "Uống nước!";
    s.applyPreset(4);                       // dark preset
    s.accentColor = QColor("#112233");
    s.save();

    const AppSettings r = AppSettings::load();
    QCOMPARE(r.catSizePercent, 65);
    QCOMPARE(r.volumePercent, 30);
    QCOMPARE(r.fontFamily, QString("DejaVu Serif"));
    QVERIFY(!r.bold);
    QCOMPARE(r.corner, 0);
    QCOMPARE(r.signTitle, QString("Uống nước!"));
    QCOMPARE(r.accentColor, QColor("#112233"));
    QCOMPARE(r.backgroundColor, QColor("#1E293B"));
    QVERIFY(r.signStyle().radius < 0.05);
    QVERIFY(AppSettings::presetNames().size() >= 4);

    // out-of-range values written by hand are clamped
    QSettings raw;
    raw.setValue("overlay/sizePercent", 9999);
    raw.setValue("audio/volumePercent", -5);
    raw.sync();
    const AppSettings c = AppSettings::load();
    QCOMPARE(c.catSizePercent, 140);
    QCOMPARE(c.volumePercent, 0);
}

void SchedulerTests::downloadsGifFromWebLink() {
    QStandardPaths::setTestModeEnabled(true);
    QFile gif(":/cats/drink.gif");
    QVERIFY(gif.open(QIODevice::ReadOnly));
    const QByteArray body = gif.readAll();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    connect(&server, &QTcpServer::newConnection, &server, [&server, &body]() {
        QTcpSocket* socket = server.nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, socket, [socket, &body]() {
            socket->readAll();
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: image/gif\r\nContent-Length: "
                          + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n");
            socket->write(body);
            socket->disconnectFromHost();
        });
    });

    SchedulerWindow window;
    window.downloadMedia(QUrl(QString("http://127.0.0.1:%1/my-web-cat.gif").arg(server.serverPort())));

    QLineEdit* mediaEdit = nullptr;
    for (auto* e : window.findChildren<QLineEdit*>()) if (e->placeholderText().startsWith("Mèo")) mediaEdit = e;
    QVERIFY(mediaEdit);
    QTRY_VERIFY_WITH_TIMEOUT(mediaEdit->text().endsWith("_my-web-cat.gif"), 15000);
    QVERIFY(QFile::exists(mediaEdit->text()));
    QVERIFY(QMovie(mediaEdit->text()).isValid());
    QCOMPARE(QFileInfo(mediaEdit->text()).size(), qint64(body.size()));
    QStandardPaths::setTestModeEnabled(false);
}

void SchedulerTests::settingsDialogFitsScreenAndFontIsChoosable() {
    const QRect av = QGuiApplication::primaryScreen()->availableGeometry();
    SettingsDialog dialog;
    dialog.show();
    QVERIFY(dialog.height() <= av.height());
    QVERIFY(dialog.width() <= av.width());
    QVERIFY(dialog.findChild<QScrollArea*>() != nullptr);   // content scrolls instead of overflowing

    auto* fonts = dialog.findChild<QFontComboBox*>();
    QVERIFY(fonts);
    QVERIFY(fonts->isEnabled());
    // (no count check: the headless Windows runner exposes no fonts to QFontComboBox)

    SchedulerWindow window;
    window.show();
    QVERIFY(window.height() <= av.height());
    QVERIFY(window.width() <= av.width());

    AppSettings s = AppSettings::defaults();
    s.italic = true;
    s.fontFamily = "DejaVu Serif";
    s.save();
    const AppSettings back = AppSettings::load();
    QVERIFY(back.italic);
    QCOMPARE(back.fontFamily, QString("DejaVu Serif"));
    QVERIFY(back.signStyle().italic);
}

QTEST_MAIN(SchedulerTests)
#include "scheduler_tests.moc"
