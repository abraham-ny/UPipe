#pragma once

#include <QFile>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QVariantList>

#include "models/MediaModels.h"

class DownloadManager : public QObject
{
    Q_OBJECT

public:
    explicit DownloadManager(QObject* parent = nullptr);

    // Where downloads go when no save path is given (inside the app's own
    // data folder when running confined on Ubuntu Touch).
    static QString defaultDirectory();

    void enqueue(const QString& url,
                 const QString& fileName,
                 const QString& savePath = QString());
    DownloadTask nextPendingTask();
    bool hasPendingTasks() const;
    int taskCount() const;
    int activeTaskCount() const;
    QVariantList taskList() const;
    bool cancelTask(const QString& taskId);
    bool pauseTask(const QString& taskId);
    bool resumeTask(const QString& taskId);
    // Removes finished and failed downloads from the list (files stay on disk).
    void clearCompleted();

signals:
    void taskChanged();

private:
    DownloadTask* findTask(const QString& taskId);
    void requestNextChunk(const QString& taskId);
    void onChunkFinished(const QString& taskId, QNetworkReply* reply);
    void finishTask(const QString& taskId, const QString& error = QString());
    void dropTransfer(const QString& taskId, bool abort);

    QList<DownloadTask> m_tasks;
    QNetworkAccessManager m_network;
    QHash<QString, QNetworkReply*> m_replies;
    QHash<QString, QFile*> m_files;
    // Bytes of the current chunk already written, per task.
    QHash<QString, qint64> m_chunkBytes;
    // Progress is reported at most every 250 ms: one signal per network read
    // (hundreds a second) kept the GUI thread busy rebuilding the download
    // list and made the app freeze during downloads.
    QElapsedTimer m_lastProgressSignal;
    void emitProgress();
};
