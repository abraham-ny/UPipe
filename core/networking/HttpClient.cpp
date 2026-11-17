#include "HttpClient.h"

#include <QEventLoop>
#include <QTimer>

HttpClient::HttpClient(QObject* parent)
    : QObject(parent)
{
}

QNetworkReply* HttpClient::get(const QUrl& url,
                              const QHash<QByteArray, QByteArray>& headers,
                              int timeoutMs)
{
    QNetworkRequest request(url);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key(), it.value());
    }

    QNetworkReply* reply = m_manager.get(request);
    if (timeoutMs > 0) {
        QTimer::singleShot(timeoutMs, reply, [reply]() {
            if (reply && reply->isRunning()) {
                reply->abort();
            }
        });
    }

    connect(reply, &QNetworkReply::finished, this, &HttpClient::onReplyFinished);
    connect(reply, SIGNAL(error(QNetworkReply::NetworkError)),
            this, SLOT(onReplyError(QNetworkReply::NetworkError)));
    return reply;
}

HttpRequestResult HttpClient::fetch(const QUrl& url,
                                  const QHash<QByteArray, QByteArray>& headers,
                                  int timeoutMs)
{
    HttpRequestResult result;

    QNetworkAccessManager manager;
    QNetworkRequest request(url);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key(), it.value());
    }

    QNetworkReply* reply = manager.get(request);
    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    if (timeoutMs > 0) {
        QTimer timer;
        timer.setSingleShot(true);
        timer.start(timeoutMs);
        connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    }

    loop.exec();

    if (reply->error() == QNetworkReply::NoError) {
        result.ok = true;
        result.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        result.body = reply->readAll();
    } else {
        result.statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        result.errorString = reply->errorString();
    }

    reply->deleteLater();
    return result;
}

void HttpClient::setRequestTimeout(int timeoutMs)
{
    m_requestTimeoutMs = timeoutMs;
}

void HttpClient::onReplyFinished()
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }

    emit requestFinished(reply);
    reply->deleteLater();
}

void HttpClient::onReplyError(QNetworkReply::NetworkError code)
{
    auto* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }

    emit requestError(reply, reply->errorString() + " (code: " + QString::number(code) + ")");
}
