#include "core/playback/PlaybackEngine.h"

PlaybackEngine::PlaybackEngine(QObject* parent)
    : QObject(parent)
{
}

void PlaybackEngine::setSource(const QString& sourceUrl)
{
    if (m_source == sourceUrl) {
        return;
    }

    m_source = sourceUrl;
    m_state = PlaybackState::Stopped;
    emit sourceChanged(m_source);
    emit stateChanged(m_state);
}

QString PlaybackEngine::source() const
{
    return m_source;
}

void PlaybackEngine::play()
{
    if (m_source.isEmpty()) {
        return;
    }

    m_state = PlaybackState::Playing;
    emit stateChanged(m_state);
}

void PlaybackEngine::pause()
{
    if (m_state == PlaybackState::Playing) {
        m_state = PlaybackState::Paused;
        emit stateChanged(m_state);
    }
}

void PlaybackEngine::stop()
{
    if (m_state == PlaybackState::Stopped) {
        return;
    }

    m_state = PlaybackState::Stopped;
    emit stateChanged(m_state);
}

PlaybackState PlaybackEngine::state() const
{
    return m_state;
}
