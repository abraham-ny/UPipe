#pragma once

#include <QHash>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QUrl>

struct HttpRequestResult
{
    bool ok = false;
    int statusCode = -1;
    QByteArray body;
    QString errorString;
};

class HttpClient : public QObject
{
    Q_OBJECT

public:
    explicit HttpClient(QObject* parent = nullptr);

    QNetworkReply* get(const QUrl& url,
                      const QHash<QByteArray, QByteArray>& headers = QHash<QByteArray, QByteArray>(),
                      int timeoutMs = 30000);

    HttpRequestResult fetch(const QUrl& url,
                            const QHash<QByteArray, QByteArray>& headers = QHash<QByteArray, QByteArray>(),
                            int timeoutMs = 30000);

    void setRequestTimeout(int timeoutMs);

signals:
    void requestFinished(QNetworkReply* reply);
    void requestError(QNetworkReply* reply, const QString& errorString);

private slots:
    void onReplyFinished();
    void onReplyError(QNetworkReply::NetworkError code);

private:
    QNetworkAccessManager m_manager;
    int m_requestTimeoutMs = 30000;
};
