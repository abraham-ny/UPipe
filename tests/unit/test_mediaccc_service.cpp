#include <QFile>
#include <QTest>

#include "models/MediaModels.h"
#include "services/mediaccc/MediaCCCService.h"

class MediaCCCServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void parseVideoFixture();
    void parseSearchFixture();
};

void MediaCCCServiceTest::parseVideoFixture()
{
    const QString fixturePath = QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/mediaccc_video_fixture.json");
    QFile fixture(fixturePath);
    QVERIFY(fixture.exists());
    QVERIFY(fixture.open(QIODevice::ReadOnly));

    const QByteArray payload = fixture.readAll();
    MediaCCCService service;
    Video video;

    QVERIFY(service.parseVideo(payload, video));
    QCOMPARE(video.title, QStringLiteral("Chaos Computer Club example talk"));
    QCOMPARE(video.author, QStringLiteral("23c3"));
    QVERIFY(!video.videoStreams.isEmpty());
    QCOMPARE(video.videoStreams.first().height, 720);
}

void MediaCCCServiceTest::parseSearchFixture()
{
    const QString fixturePath = QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/mediaccc_search_fixture.json");
    QFile fixture(fixturePath);
    QVERIFY(fixture.exists());
    QVERIFY(fixture.open(QIODevice::ReadOnly));

    const QByteArray payload = fixture.readAll();
    MediaCCCService service;
    QList<SearchResult> results;

    QVERIFY(service.parseSearch(payload, results));
    QCOMPARE(results.size(), 1);
    QCOMPARE(results.first().title, QStringLiteral("Example CCC talk"));
    QCOMPARE(results.first().type, QStringLiteral("video"));
}

QTEST_MAIN(MediaCCCServiceTest)
#include "test_mediaccc_service.moc"
