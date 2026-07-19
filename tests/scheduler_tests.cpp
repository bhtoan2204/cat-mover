#include "scheduler_window.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QMetaObject>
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

QTEST_MAIN(SchedulerTests)
#include "scheduler_tests.moc"
