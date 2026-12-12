#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

#include "app/Application.h"
#include "core/database/DatabaseManager.h"

class DatabaseManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void settingsAndHistoryRoundTrip();
    void appSettingsAndSearchHistoryIntegration();
    void appHonorsHistoryPreferences();
    void appServiceCatalogIntegration();
    void appSearchPipelineIntegration();
    void appSearchFailsClearlyWhenNetworkFails();
    void appVideoExtractionIntegration();
    void appYouTubeExtractionIntegration();
    void appPlaybackAndDownloadIntegration();
    void subscriptionAndPlaylistRoundTrip();
    void watchHistoryRoundTrip();
};

void DatabaseManagerTest::settingsAndHistoryRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString dbPath = tempDir.path() + QStringLiteral("/upipe.db");
    DatabaseManager db;
    QVERIFY(db.open(dbPath));

    QVERIFY(db.setSetting(QStringLiteral("theme"), QStringLiteral("light")));
    QCOMPARE(db.getSetting(QStringLiteral("theme")), QStringLiteral("light"));
    QVERIFY(db.setSetting(QStringLiteral("theme"), QStringLiteral("true_black")));
    QCOMPARE(db.getSetting(QStringLiteral("theme")), QStringLiteral("true_black"));

    QVERIFY(db.addSearchHistory(QStringLiteral("cats"), QStringLiteral("soundcloud")));
    QStringList history = db.searchHistory();
    QVERIFY(history.contains(QStringLiteral("cats")));

    QVERIFY(db.addSearchHistory(QStringLiteral("cats"), QStringLiteral("soundcloud")));
    QCOMPARE(db.searchHistory().size(), 1);
}

void DatabaseManagerTest::appSettingsAndSearchHistoryIntegration()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    UPipeApplication app;
    QVERIFY(app.openDatabase(tempDir.path() + QStringLiteral("/upipe.db")));
    QVERIFY(app.setSetting(QStringLiteral("theme"), QStringLiteral("light")));
    QCOMPARE(app.getSetting(QStringLiteral("theme")).toString(), QStringLiteral("light"));
    QVERIFY(app.setSetting(QStringLiteral("theme"), QStringLiteral("true_black")));
    QCOMPARE(app.getSetting(QStringLiteral("theme")).toString(), QStringLiteral("true_black"));

    QVERIFY(app.saveSearch(QStringLiteral("cats"), QStringLiteral("soundcloud")));
    QVERIFY(app.recentSearches().contains(QStringLiteral("cats")));
}

void DatabaseManagerTest::appHonorsHistoryPreferences()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    UPipeApplication app;
    QVERIFY(app.openDatabase(tempDir.path() + QStringLiteral("/upipe.db")));
    QVERIFY(app.setSetting(QStringLiteral("saveSearchHistory"), QStringLiteral("false")));
    QVERIFY(app.setSetting(QStringLiteral("saveWatchHistory"), QStringLiteral("false")));

    QVERIFY(!app.saveSearch(QStringLiteral("private query"), QStringLiteral("youtube")));
    QVERIFY(app.recentSearches().isEmpty());
    QVERIFY(!app.saveWatchPosition(QStringLiteral("youtube"), QStringLiteral("video-1"), QStringLiteral("Private video"), 37));
    QVERIFY(app.watchHistory().isEmpty());
    QCOMPARE(app.playbackPosition(), 37);

    QVERIFY(app.setSetting(QStringLiteral("saveSearchHistory"), QStringLiteral("true")));
    QVERIFY(app.setSetting(QStringLiteral("saveWatchHistory"), QStringLiteral("true")));
    QVERIFY(app.saveSearch(QStringLiteral("saved query"), QStringLiteral("youtube")));
    QVERIFY(app.saveWatchPosition(QStringLiteral("youtube"), QStringLiteral("video-2"), QStringLiteral("Saved video"), 42));
    QCOMPARE(app.recentSearches().size(), 1);
    QCOMPARE(app.watchHistory().size(), 1);
}

void DatabaseManagerTest::appServiceCatalogIntegration()
{
    UPipeApplication app;

    const QStringList services = app.availableServices();
    QVERIFY(services.contains(QStringLiteral("soundcloud")));
    QVERIFY(services.contains(QStringLiteral("peertube")));
    QVERIFY(services.contains(QStringLiteral("youtube")));
    QVERIFY(services.contains(QStringLiteral("youtube_music")));
    QVERIFY(app.supportsSearch(QStringLiteral("soundcloud")));
    QVERIFY(app.supportsSearch(QStringLiteral("youtube")));
    QVERIFY(!app.supportsSearch(QStringLiteral("youtube_music")));
    QVERIFY(!app.supportsSearch(QStringLiteral("unknown")));
}

void DatabaseManagerTest::appSearchPipelineIntegration()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    const QUrl url(QStringLiteral("http://127.0.0.1:%1/tracks").arg(server.serverPort()));
    QObject::connect(&server, &QTcpServer::newConnection, [&server]() {
        QTcpSocket* socket = server.nextPendingConnection();
        if (!socket) {
            return;
        }

        QJsonObject user;
        user.insert(QStringLiteral("username"), QStringLiteral("Test Artist"));

        QJsonObject track;
        track.insert(QStringLiteral("id"), 1234);
        track.insert(QStringLiteral("title"), QStringLiteral("Example track"));
        track.insert(QStringLiteral("permalink_url"), QStringLiteral("https://soundcloud.com/testartist/example-track"));
        track.insert(QStringLiteral("artwork_url"), QStringLiteral("https://example.com/artwork.jpg"));
        track.insert(QStringLiteral("user"), user);

        QJsonArray collection;
        collection.append(track);

        QJsonObject payload;
        payload.insert(QStringLiteral("collection"), collection);

        const QByteArray response = QJsonDocument(payload).toJson(QJsonDocument::Compact);
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(response.size()) + "\r\nConnection: close\r\n\r\n" + response);
        socket->flush();
        socket->close();
        socket->deleteLater();
    });

    UPipeApplication app;
    const QVariantList results = app.search(QStringLiteral("soundcloud"), QStringLiteral("cats"), url);
    QVERIFY(!results.isEmpty());
    QCOMPARE(results.first().toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Example track"));
    QVERIFY(app.recentSearches().contains(QStringLiteral("cats")));
}

void DatabaseManagerTest::appSearchFailsClearlyWhenNetworkFails()
{
    UPipeApplication app;
    const QVariantList results = app.search(QStringLiteral("soundcloud"), QStringLiteral("cats"), QUrl(QStringLiteral("https://example.invalid/not-found")));
    QVERIFY(results.isEmpty());
    QVERIFY(app.status().startsWith(QStringLiteral("Search failed:")));
}

void DatabaseManagerTest::appVideoExtractionIntegration()
{
    UPipeApplication app;
    const QVariantMap video = app.extractVideo(QStringLiteral("soundcloud"), QStringLiteral("1234"),
        QUrl::fromLocalFile(QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/soundcloud_track_fixture.json")));
    QVERIFY(!video.isEmpty());
    QCOMPARE(video.value(QStringLiteral("title")).toString(), QStringLiteral("Example track"));
    QVERIFY(!video.value(QStringLiteral("audioStreams")).toList().isEmpty());
}

void DatabaseManagerTest::appYouTubeExtractionIntegration()
{
    UPipeApplication app;
    const QVariantMap video = app.extractVideo(
        QStringLiteral("youtube"),
        QStringLiteral("dQw4w9WgXcQ"));

    if (video.value(QStringLiteral("id")).toString().isEmpty()) {
        QSKIP("Live YouTube extraction unavailable (needs network and yt-dlp)");
    }
    QCOMPARE(video.value(QStringLiteral("id")).toString(), QStringLiteral("dQw4w9WgXcQ"));
    QVERIFY(!video.value(QStringLiteral("title")).toString().isEmpty());
    QVERIFY(!video.value(QStringLiteral("audioStreams")).toList().isEmpty()
        || !video.value(QStringLiteral("videoStreams")).toList().isEmpty());
}

void DatabaseManagerTest::subscriptionAndPlaylistRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    DatabaseManager db;
    QVERIFY(db.open(tempDir.path() + QStringLiteral("/library.db")));
    QVERIFY(db.addSubscription(QStringLiteral("youtube"), QStringLiteral("channel-1"), QStringLiteral("Example Channel")));
    QCOMPARE(db.subscriptions().size(), 1);
    QVERIFY(db.createPlaylist(QStringLiteral("Favorites")));
    QCOMPARE(db.playlists().size(), 1);
}

void DatabaseManagerTest::watchHistoryRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    DatabaseManager db;
    QVERIFY(db.open(tempDir.path() + QStringLiteral("/history.db")));
    QVERIFY(db.saveWatchHistory(QStringLiteral("youtube"), QStringLiteral("video-1"), QStringLiteral("Example Video"), 42));

    const QVariantList history = db.watchHistory();
    QCOMPARE(history.size(), 1);
    QCOMPARE(history.first().toMap().value(QStringLiteral("positionSeconds")).toInt(), 42);
}

void DatabaseManagerTest::appPlaybackAndDownloadIntegration()
{
    UPipeApplication app;
    const QUrl fixture = QUrl::fromLocalFile(QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/soundcloud_track_fixture.json"));
    QVERIFY(app.playMedia(QStringLiteral("soundcloud"), QStringLiteral("1234"), fixture));
    QCOMPARE(app.playbackSource(), QStringLiteral("https://api.soundcloud.com/tracks/1234/stream?client_id=demo"));
    QCOMPARE(app.playbackState(), static_cast<int>(PlaybackState::Playing));

    QVERIFY(app.downloadMedia(QStringLiteral("soundcloud"), QStringLiteral("1234"), QStringLiteral("example-track.mp3"), fixture));
    QCOMPARE(app.pendingDownloadCount(), 1);
}

QTEST_MAIN(DatabaseManagerTest)
#include "test_database.moc"
