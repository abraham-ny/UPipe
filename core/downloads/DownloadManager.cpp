#include "core/downloads/DownloadManager.h"

#include <QUuid>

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

void DownloadManager::clearCompleted()
{
    m_tasks.clear();
}
