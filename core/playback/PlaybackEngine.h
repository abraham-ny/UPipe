#pragma once

#include <QObject>
#include <QString>

enum class PlaybackState
{
    Stopped,
    Playing,
    Paused
};

class PlaybackEngine : public QObject
{
    Q_OBJECT

public:
    explicit PlaybackEngine(QObject* parent = nullptr);

    void setSource(const QString& sourceUrl);
    QString source() const;

    void play();
    void pause();
    void stop();

    PlaybackState state() const;

signals:
    void stateChanged(PlaybackState state);
    void sourceChanged(const QString& sourceUrl);

private:
    QString m_source;
    PlaybackState m_state = PlaybackState::Stopped;
};
