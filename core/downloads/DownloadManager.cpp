#include "core/downloads/DownloadManager.h"

#include <QDir>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUuid>
#include <QVariantMap>

namespace
{
// Media hosts (notably YouTube's googlevideo.com) throttle or cut off one long
// open-ended request, which left truncated files. Ranged requests of this size
// are what yt-dlp uses too.
constexpr qint64 kChunkSize = 10 * 1024 * 1024;

QString stateOf(const DownloadTask& task)
{
    return task.state.isEmpty() ? QStringLiteral("downloading") : task.state;
}
}

DownloadManager::DownloadManager(QObject* parent)
    : QObject(parent)
{
    // Qt 5 does not follow redirects by default; stream URLs often redirect.
    m_network.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
}

QString DownloadManager::defaultDirectory()
{
    if (qEnvironmentVariableIsSet("APP_ID")) {
        // Confined Ubuntu Touch app: only the app's own folders are writable.
        return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/Downloads");
    }
    QString destination = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (destination.isEmpty()) {
        destination = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    return destination;
}

void DownloadManager::enqueue(const QString& url,
                              const QString& fileName,
                              const QString& savePath)
{
    if (url.isEmpty() || fileName.isEmpty()) {
        return;
    }

    const QString destination = savePath.isEmpty() ? defaultDirectory() : savePath;
    QDir().mkpath(destination);

    DownloadTask task;
    task.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    task.url = url;
    task.fileName = fileName;
    task.savePath = destination + QLatin1Char('/') + fileName;
    task.active = true;
    task.state = QStringLiteral("downloading");
    m_tasks.append(task);

    QFile* file = new QFile(task.savePath, this);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const QString error = file->errorString();
        delete file;
        finishTask(task.id, error);
        return;
    }
    m_files.insert(task.id, file);
    requestNextChunk(task.id);
    emit taskChanged();
}

void DownloadManager::emitProgress()
{
    if (m_lastProgressSignal.isValid() && m_lastProgressSignal.elapsed() < 250) {
        return;
    }
    m_lastProgressSignal.restart();
    emit taskChanged();
}

DownloadTask* DownloadManager::findTask(const QString& taskId)
{
    for (DownloadTask& task : m_tasks) {
        if (task.id == taskId) {
            return &task;
        }
    }
    return nullptr;
}

void DownloadManager::requestNextChunk(const QString& taskId)
{
    DownloadTask* task = findTask(taskId);
    if (!task) {
        return;
    }

    QNetworkRequest request{QUrl(task->url)};
    const qint64 start = task->downloadedBytes;
    qint64 end = start + kChunkSize - 1;
    if (task->totalBytes > 0) {
        end = qMin(end, task->totalBytes - 1);
    }
    request.setRawHeader("Range", QStringLiteral("bytes=%1-%2").arg(start).arg(end).toLatin1());

    QNetworkReply* reply = m_network.get(request);
    m_replies.insert(taskId, reply);
    m_chunkBytes.insert(taskId, 0);

    connect(reply, &QNetworkReply::readyRead, this, [this, taskId, reply]() {
        if (m_replies.value(taskId) != reply) {
            return;
        }
        QFile* output = m_files.value(taskId);
        DownloadTask* current = findTask(taskId);
        if (!output || !current) {
            return;
        }
        const QByteArray data = reply->readAll();
        output->write(data);
        m_chunkBytes[taskId] += data.size();
        const qint64 done = current->downloadedBytes + m_chunkBytes.value(taskId);
        if (current->totalBytes > 0) {
            current->progress = static_cast<int>((done * 100) / current->totalBytes);
        }
        emitProgress();
    });
    connect(reply, &QNetworkReply::metaDataChanged, this, [this, taskId, reply]() {
        DownloadTask* current = findTask(taskId);
        if (!current || m_replies.value(taskId) != reply) {
            return;
        }
        // "Content-Range: bytes 0-10485759/17061142" tells the full size.
        static const QRegularExpression totalPattern(QStringLiteral("/(\\d+)\\s*$"));
        const QString range = QString::fromLatin1(reply->rawHeader("Content-Range"));
        const QRegularExpressionMatch match = totalPattern.match(range);
        if (match.hasMatch()) {
            current->totalBytes = match.captured(1).toLongLong();
        } else if (current->downloadedBytes == 0) {
            const qint64 length = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
            if (length > 0) {
                current->totalBytes = length;
            }
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, taskId, reply]() {
        onChunkFinished(taskId, reply);
    });
}

void DownloadManager::onChunkFinished(const QString& taskId, QNetworkReply* reply)
{
    reply->deleteLater();
    if (m_replies.value(taskId) != reply) {
        return; // paused, cancelled or replaced
    }
    m_replies.remove(taskId);

    DownloadTask* task = findTask(taskId);
    if (!task) {
        return;
    }

    const qint64 received = m_chunkBytes.take(taskId);
    task->downloadedBytes += received;

    if (reply->error() != QNetworkReply::NoError) {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 416 && task->totalBytes > 0 && task->downloadedBytes >= task->totalBytes) {
            finishTask(taskId);
        } else {
            finishTask(taskId, reply->errorString());
        }
        return;
    }

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 206) {
        // The server ignored the range (or this is not HTTP): the whole file came
        // in one response. Check that nothing is missing.
        if (task->totalBytes > 0 && task->downloadedBytes < task->totalBytes) {
            finishTask(taskId, QStringLiteral("Download incomplete (%1 of %2 bytes)")
                .arg(task->downloadedBytes).arg(task->totalBytes));
        } else {
            finishTask(taskId);
        }
        return;
    }

    if (task->totalBytes > 0 && task->downloadedBytes >= task->totalBytes) {
        finishTask(taskId);
    } else if (received == 0) {
        finishTask(taskId, QStringLiteral("The server sent no data"));
    } else {
        requestNextChunk(taskId);
    }
    emit taskChanged();
}

void DownloadManager::finishTask(const QString& taskId, const QString& error)
{
    dropTransfer(taskId, false);
    if (DownloadTask* task = findTask(taskId)) {
        task->active = false;
        task->paused = false;
        task->error = error;
        task->state = error.isEmpty() ? QStringLiteral("finished") : QStringLiteral("failed");
        if (error.isEmpty()) {
            task->progress = 100;
            if (task->totalBytes <= 0) {
                task->totalBytes = task->downloadedBytes;
            }
        }
    }
    emit taskChanged();
}

void DownloadManager::dropTransfer(const QString& taskId, bool abort)
{
    if (QNetworkReply* reply = m_replies.take(taskId)) {
        if (abort) {
            reply->abort();
        }
        reply->deleteLater();
    }
    m_chunkBytes.remove(taskId);
    if (QFile* file = m_files.take(taskId)) {
        file->close();
        delete file;
    }
}

DownloadTask DownloadManager::nextPendingTask()
{
    if (m_tasks.isEmpty()) {
        return DownloadTask();
    }

    DownloadTask task = m_tasks.takeFirst();
    dropTransfer(task.id, true);
    task.active = true;
    task.paused = false;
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

int DownloadManager::activeTaskCount() const
{
    int count = 0;
    for (const DownloadTask& task : m_tasks) {
        const QString state = stateOf(task);
        if (state == QStringLiteral("downloading") || state == QStringLiteral("paused")) {
            ++count;
        }
    }
    return count;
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
        item.insert(QStringLiteral("state"), stateOf(task));
        item.insert(QStringLiteral("error"), task.error);
        item.insert(QStringLiteral("downloadedBytes"), task.downloadedBytes + m_chunkBytes.value(task.id));
        item.insert(QStringLiteral("totalBytes"), task.totalBytes);
        tasks.append(item);
    }
    return tasks;
}

bool DownloadManager::cancelTask(const QString& taskId)
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == taskId) {
            const bool finished = m_tasks[i].state == QStringLiteral("finished");
            const QString path = m_tasks[i].savePath;
            dropTransfer(taskId, true);
            m_tasks.removeAt(i);
            if (!finished && !path.isEmpty()) {
                QFile::remove(path); // drop the partial file
            }
            emit taskChanged();
            return true;
        }
    }
    return false;
}

bool DownloadManager::pauseTask(const QString& taskId)
{
    DownloadTask* task = findTask(taskId);
    if (!task || stateOf(*task) != QStringLiteral("downloading")) {
        return task != nullptr;
    }
    // Keep what this chunk already wrote; resume continues from there.
    task->downloadedBytes += m_chunkBytes.value(taskId);
    dropTransfer(taskId, true);
    task->paused = true;
    task->active = false;
    task->state = QStringLiteral("paused");
    emit taskChanged();
    return true;
}

bool DownloadManager::resumeTask(const QString& taskId)
{
    DownloadTask* task = findTask(taskId);
    if (!task) {
        return false;
    }
    const QString state = stateOf(*task);
    if (state == QStringLiteral("finished") || state == QStringLiteral("downloading")) {
        return true;
    }

    dropTransfer(taskId, true);
    if (state == QStringLiteral("failed")) {
        // Start over; the stream URL may have been the problem.
        task->downloadedBytes = 0;
        task->totalBytes = 0;
        task->progress = 0;
    }

    QFile* output = new QFile(task->savePath, this);
    const QIODevice::OpenMode mode = task->downloadedBytes > 0
        ? QIODevice::WriteOnly | QIODevice::Append
        : QIODevice::WriteOnly | QIODevice::Truncate;
    if (!output->open(mode)) {
        const QString error = output->errorString();
        delete output;
        finishTask(taskId, error);
        return true;
    }
    if (output->size() != task->downloadedBytes) {
        // File changed on disk: restart cleanly.
        output->close();
        output->open(QIODevice::WriteOnly | QIODevice::Truncate);
        task->downloadedBytes = 0;
    }

    task->paused = false;
    task->active = true;
    task->error.clear();
    task->state = QStringLiteral("downloading");
    m_files.insert(taskId, output);
    requestNextChunk(taskId);
    emit taskChanged();
    return true;
}

void DownloadManager::clearCompleted()
{
    for (int i = m_tasks.size() - 1; i >= 0; --i) {
        const QString state = stateOf(m_tasks[i]);
        if (state == QStringLiteral("finished") || state == QStringLiteral("failed")) {
            m_tasks.removeAt(i);
        }
    }
    emit taskChanged();
}
