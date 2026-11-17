#pragma once

#include <QList>
#include <QObject>
#include <QVariantList>
#include <QNetworkReply>
#include <QNetworkAccessManager>
#include <QHash>
#include <QFile>

#include "models/MediaModels.h"

class DownloadManager : public QObject
{
    Q_OBJECT

public:
    explicit DownloadManager(QObject* parent = nullptr);

    void enqueue(const QString& url,
                 const QString& fileName,
                 const QString& savePath = QString());
    DownloadTask nextPendingTask();
    bool hasPendingTasks() const;
    int taskCount() const;
    QVariantList taskList() const;
    bool cancelTask(const QString& taskId);
    bool pauseTask(const QString& taskId);
    bool resumeTask(const QString& taskId);
    void clearCompleted();

signals:
    void taskChanged();

private slots:
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void onDownloadFinished();

private:
    QList<DownloadTask> m_tasks;
    QNetworkAccessManager m_network;
    QHash<QString, QNetworkReply*> m_replies;
    QHash<QString, QFile*> m_files;
};
