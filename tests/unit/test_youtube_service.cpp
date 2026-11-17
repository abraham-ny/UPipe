#include <QFile>
#include <QTest>

#include "services/youtube/YouTubeService.h"

class YouTubeServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesFixtureSearch();
    void rejectsEmptyPlaylistWrapper();
    void parsesFixtureVideo();
};

void YouTubeServiceTest::parsesFixtureSearch()
{
    QFile fixture(QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/youtube_search_fixture.json"));
    QVERIFY(fixture.open(QIODevice::ReadOnly));

    YouTubeService service;
    QList<SearchResult> results;
    QVERIFY(service.parseSearch(fixture.readAll(), results));
    QCOMPARE(results.size(), 1);
    QCOMPARE(results.first().id, QStringLiteral("dQw4w9WgXcQ"));
    QCOMPARE(results.first().title, QStringLiteral("Example Video"));
    QCOMPARE(results.first().author, QStringLiteral("Example Artist"));
}

void YouTubeServiceTest::rejectsEmptyPlaylistWrapper()
{
    YouTubeService service;
    QList<SearchResult> results;
    const QByteArray payload = R"({"id":"test","title":"test","_type":"playlist","entries":[]})";
    QVERIFY(!service.parseSearch(payload, results));
    QVERIFY(results.isEmpty());
}

void YouTubeServiceTest::parsesFixtureVideo()
{
    QFile fixture(QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/youtube_video_fixture.json"));
    QVERIFY(fixture.open(QIODevice::ReadOnly));

    YouTubeService service;
    Video video;
    QVERIFY(service.parseVideo(fixture.readAll(), video));
    QCOMPARE(video.id, QStringLiteral("dQw4w9WgXcQ"));
    QCOMPARE(video.title, QStringLiteral("Example Video"));
    QCOMPARE(video.durationSeconds, 213);
    QCOMPARE(video.audioStreams.size(), 1);
    QCOMPARE(video.videoStreams.size(), 1);
}

QTEST_APPLESS_MAIN(YouTubeServiceTest)
#include "test_youtube_service.moc"
