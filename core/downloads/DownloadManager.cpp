#include "core/downloads/DownloadManager.h"

#include <QVariantMap>

#include <QUuid>
#include <QDir>
#include <QStandardPaths>
#include <QNetworkRequest>

DownloadManager::DownloadManager(QObject* parent)
    : QObject(parent)
{
}

void DownloadManager::enqueue(const QString& url,
                             const QString& fileName,
                             const QString& savePath)
{
    if (url.isEmpty() || fileName.isEmpty()) {
        return;
    }

    DownloadTask task;
    task.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    task.url = url;
    task.fileName = fileName;
    task.savePath = savePath;
    task.progress = 0;
    task.active = true;
    task.paused = false;
    m_tasks.append(task);

    QString destination = savePath;
    if (destination.isEmpty() && qEnvironmentVariableIsSet("APP_ID")) {
        // Confined Ubuntu Touch app: only the app's own folders are writable.
        destination = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/Downloads");
    }
    if (destination.isEmpty()) {
        destination = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    }
    if (destination.isEmpty()) {
        destination = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    QDir().mkpath(destination);
    task.savePath = destination + QLatin1Char('/') + fileName;
    for (DownloadTask& existing : m_tasks) {
        if (existing.id == task.id) {
            existing.savePath = task.savePath;
            break;
        }
    }

    QFile* file = new QFile(task.savePath, this);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        delete file;
        cancelTask(task.id);
        emit taskChanged();
        return;
    }

    QNetworkReply* reply = m_network.get(QNetworkRequest(QUrl(url)));
    m_replies.insert(task.id, reply);
    m_files.insert(task.id, file);
    connect(reply, &QNetworkReply::downloadProgress, this, &DownloadManager::onDownloadProgress);
    connect(reply, &QNetworkReply::readyRead, this, [this, reply, taskId = task.id]() {
        QFile* output = m_files.value(taskId);
        if (output) {
            output->write(reply->readAll());
        }
    });
    connect(reply, &QNetworkReply::finished, this, &DownloadManager::onDownloadFinished);
    emit taskChanged();
}

DownloadTask DownloadManager::nextPendingTask()
{
    if (m_tasks.isEmpty()) {
        return DownloadTask();
    }

    DownloadTask task = m_tasks.first();
    task.active = true;
    task.paused = false;
    m_tasks.removeFirst();
    return task;
}

bool DownloadManager::hasPendingTasks() const
{
    return !m_tasks.isEmpty();
}

int DownloadManager::taskCount() const
{
    return m_tasks.size();
}

QVariantList DownloadManager::taskList() const
{
    QVariantList tasks;
    for (const DownloadTask& task : m_tasks) {
        QVariantMap item;
        item.insert(QStringLiteral("id"), task.id);
        item.insert(QStringLiteral("title"), task.fileName);
        item.insert(QStringLiteral("url"), task.url);
        item.insert(QStringLiteral("progress"), task.progress);
        item.insert(QStringLiteral("active"), task.active);
        item.insert(QStringLiteral("paused"), task.paused);
        item.insert(QStringLiteral("savePath"), task.savePath);
        tasks.append(item);
    }
    return tasks;
}

void DownloadManager::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }

    const QString taskId = m_replies.key(reply);
    for (DownloadTask& task : m_tasks) {
        if (task.id == taskId) {
            task.totalBytes = bytesTotal;
            task.downloadedBytes = bytesReceived;
            task.progress = bytesTotal > 0 ? static_cast<int>((bytesReceived * 100) / bytesTotal) : 0;
            break;
        }
    }
    emit taskChanged();
}

void DownloadManager::onDownloadFinished()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }

    const QString taskId = m_replies.key(reply);
    QFile* file = m_files.take(taskId);
    if (file) {
        file->flush();
        file->close();
        delete file;
    }

    for (DownloadTask& task : m_tasks) {
        if (task.id == taskId) {
            task.active = reply->error() == QNetworkReply::NoError;
            task.paused = false;
            if (reply->error() == QNetworkReply::NoError) {
                task.progress = 100;
            }
            break;
        }
    }

    m_replies.remove(taskId);
    reply->deleteLater();
    emit taskChanged();
}

bool DownloadManager::cancelTask(const QString& taskId)
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == taskId) {
            if (QNetworkReply* reply = m_replies.take(taskId)) {
                reply->abort();
                reply->deleteLater();
            }
            if (QFile* file = m_files.take(taskId)) {
                file->close();
                delete file;
            }
            m_tasks.removeAt(i);
            return true;
        }
    }
    return false;
}

bool DownloadManager::pauseTask(const QString& taskId)
{
    for (DownloadTask& task : m_tasks) {
        if (task.id == taskId) {
            task.paused = true;
            task.active = false;
            if (QNetworkReply* reply = m_replies.value(taskId)) {
                reply->abort();
            }
            emit taskChanged();
            return true;
        }
    }
    return false;
}

bool DownloadManager::resumeTask(const QString& taskId)
{
    for (DownloadTask& task : m_tasks) {
        if (task.id == taskId) {
            task.paused = false;
            task.active = true;

            QFile* file = m_files.take(taskId);
            if (file) {
                file->close();
                delete file;
            }
            if (QNetworkReply* oldReply = m_replies.take(taskId)) {
                oldReply->deleteLater();
            }

            QFile* output = new QFile(task.savePath, this);
            if (output->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                QNetworkReply* reply = m_network.get(QNetworkRequest(QUrl(task.url)));
                m_replies.insert(taskId, reply);
                m_files.insert(taskId, output);
                connect(reply, &QNetworkReply::downloadProgress, this, &DownloadManager::onDownloadProgress);
                connect(reply, &QNetworkReply::readyRead, this, [this, reply, taskId]() {
                    QFile* destination = m_files.value(taskId);
                    if (destination) {
                        destination->write(reply->readAll());
                    }
                });
                connect(reply, &QNetworkReply::finished, this, &DownloadManager::onDownloadFinished);
            } else {
                delete output;
                task.active = false;
            }
            emit taskChanged();
            return true;
        }
    }
    return false;
}

void DownloadManager::clearCompleted()
{
    m_tasks.clear();
}
