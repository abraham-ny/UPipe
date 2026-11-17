#pragma once

#include <QList>
#include <QObject>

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
    void clearCompleted();

private:
    QList<DownloadTask> m_tasks;
};
