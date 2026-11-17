#include <QTest>

#include "core/downloads/DownloadManager.h"
#include "core/playback/PlaybackEngine.h"

class PlaybackDownloadTest : public QObject
{
    Q_OBJECT

private slots:
    void playbackStateTransitions();
    void downloadQueueFlows();
};

void PlaybackDownloadTest::playbackStateTransitions()
{
    PlaybackEngine engine;
    engine.setSource(QStringLiteral("https://example.com/audio.mp3"));
    QCOMPARE(engine.state(), PlaybackState::Stopped);

    engine.play();
    QCOMPARE(engine.state(), PlaybackState::Playing);

    engine.pause();
    QCOMPARE(engine.state(), PlaybackState::Paused);

    engine.stop();
    QCOMPARE(engine.state(), PlaybackState::Stopped);
}

void PlaybackDownloadTest::downloadQueueFlows()
{
    DownloadManager manager;
    manager.enqueue(QStringLiteral("https://example.com/audio.mp3"), QStringLiteral("audio.mp3"));
    manager.enqueue(QStringLiteral("https://example.com/video.mp4"), QStringLiteral("video.mp4"));

    QCOMPARE(manager.taskCount(), 2);
    QVERIFY(manager.hasPendingTasks());

    DownloadTask first = manager.nextPendingTask();
    QVERIFY(!first.url.isEmpty());
    QCOMPARE(first.fileName, QStringLiteral("audio.mp3"));

    QCOMPARE(manager.taskCount(), 1);
    const QVariantList tasks = manager.taskList();
    QCOMPARE(tasks.size(), 1);
    const QString remainingId = tasks.first().toMap().value(QStringLiteral("id")).toString();
    QVERIFY(manager.pauseTask(remainingId));
    QVERIFY(manager.resumeTask(remainingId));
    QVERIFY(manager.cancelTask(remainingId));
    QCOMPARE(manager.taskCount(), 0);
}

QTEST_MAIN(PlaybackDownloadTest)
#include "test_playback_download.moc"
