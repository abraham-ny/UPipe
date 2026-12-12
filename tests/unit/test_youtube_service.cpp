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
    void parsesMuxedFormatMetadata();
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
    QCOMPARE(video.audioStreams.first().codec, QStringLiteral("opus"));
    QCOMPARE(video.audioStreams.first().extension, QStringLiteral("webm"));
    QCOMPARE(video.audioStreams.first().sizeBytes, qint64(1234567));
    QVERIFY(video.audioStreams.first().sizeIsApproximate);
    QCOMPARE(video.videoStreams.size(), 1);
    QCOMPARE(video.videoStreams.first().videoCodec, QStringLiteral("avc1"));
    QCOMPARE(video.videoStreams.first().extension, QStringLiteral("mp4"));
    QCOMPARE(video.videoStreams.first().sizeBytes, qint64(45678901));
    QVERIFY(!video.videoStreams.first().sizeIsApproximate);
    QVERIFY(!video.videoStreams.first().hasAudio);
}

void YouTubeServiceTest::parsesMuxedFormatMetadata()
{
    YouTubeService service;
    Video video;
    const QByteArray payload = R"({"id":"muxed","title":"Muxed example","formats":[{"format_id":"18","ext":"mp4","url":"https://example.com/muxed.mp4","acodec":"mp4a.40.2","vcodec":"avc1.42001E","width":640,"height":360,"tbr":500,"filesize":123456}]})";

    QVERIFY(service.parseVideo(payload, video));
    QCOMPARE(video.videoStreams.size(), 1);
    QVERIFY(video.videoStreams.first().hasAudio);
    QCOMPARE(video.videoStreams.first().audioCodec, QStringLiteral("mp4a.40.2"));
    QCOMPARE(video.videoStreams.first().videoCodec, QStringLiteral("avc1.42001E"));
    QCOMPARE(video.videoStreams.first().sizeBytes, qint64(123456));
}

QTEST_APPLESS_MAIN(YouTubeServiceTest)
#include "test_youtube_service.moc"
