#include "SdController.h"
#include "StringUtils.h"
#include <esp_heap_caps.h>
#include <cstdlib>
#include <cstring>

bool SdController::begin()
{
    if (!m_tracks) m_tracks = static_cast<SdFileEntry *>(heap_caps_calloc(SdDirectory::MAX_ENTRIES, sizeof(SdFileEntry), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    return m_tracks != nullptr;
}

SdController::~SdController() { free(m_tracks); }

void SdController::update()
{
    const auto card = m_sd.snapshot();
    if (m_count && !m_sd.mediaValid(m_mediaGeneration))
    {
        m_count = m_current = 0;
        m_repeatMode = RepeatMode::Off;
        stopShuffle();
    }
    if (card.generation != m_seenGeneration)
    {
        cancelFolder();
        m_folderSequence = false;
        m_repeatMode = RepeatMode::Off;
        stopShuffle();
        m_seenGeneration = card.generation;
        stringutils::safeCopyUtf8(m_path, "/");
        m_waiting = m_browserOpened;
    }
    if (m_waiting && card.state == SdSnapshot::State::Ready)
        m_waiting = !navigate(m_path);
    const auto sound = m_audio.snapshot();
    if (m_wasFile && sound.source != RadioSnapshot::Source::File)
    {
        m_repeatMode = RepeatMode::Off;
        m_playGeneration = 0;
        stopShuffle();
    }
    m_wasFile = sound.source == RadioSnapshot::Source::File;
    if (m_shufflePick)
    {
        const auto pick = m_sd.randomPick();
        if (pick.requestId == m_shufflePick && pick.state != SdRandomSnapshot::State::Searching)
        {
            m_shufflePick = 0;
            acceptShuffle(pick);
        }
    }
    if (m_folderRequest)
    {
        const auto browser = m_sd.browser();
        // Ein späterer Quellbefehl oder Browserauftrag darf nicht vom Ordnerstart überholt werden.
        if (sound.generation != m_folderAudioGeneration || browser.requestId != m_folderRequest)
            cancelFolder();
        else if (browser.state == SdDirectory::State::Error || browser.state == SdDirectory::State::Cancelled)
        {
            m_folderRequest = 0;
            m_folderState = FolderState::Error;
        }
        else if (browser.state == SdDirectory::State::Ready || browser.state == SdDirectory::State::Limit)
        {
            size_t count = 0;
            if (m_sd.copyTracks(m_folderRequest, m_tracks, SdDirectory::MAX_ENTRIES, count))
            {
                m_folderRequest = 0;
                if (browser.state == SdDirectory::State::Limit || browser.skipped) m_folderState = FolderState::Limited;
                else if (!count) m_folderState = browser.count ? FolderState::Subfolders : FolderState::Empty;
                else m_folderState = FolderState::None;
                if (count)
                {
                    m_count = count;
                    m_current = 0;
                    m_mediaGeneration = browser.generation;
                    m_folderSequence = true;
                    if (!play()) m_folderState = FolderState::Error;
                }
            }
        }
        return;
    }
    const auto *track = selected();
    const bool current = track && sound.source == RadioSnapshot::Source::File && sound.generation == m_playGeneration &&
                         sound.mediaGeneration == m_mediaGeneration && !strcmp(sound.filePath, track->path);
    if (current && sound.state == RadioSnapshot::State::Error && m_shuffle)
    {
        // Ein nicht abspielbarer Titel wird genau einmal gezählt.
        m_playGeneration = 0;
        skipShuffle();
    }
    else if (current && sound.state == RadioSnapshot::State::Playing && m_shuffle)
    {
        m_shuffleFailures = 0;
        // Der nächste Titel liegt bereit, bevor der laufende endet. So schaltet das Titelende ohne Suchpause weiter.
        if (!m_shufflePick && m_shuffleNextState == ShuffleNext::None && m_current + 1 >= m_count) requestShuffle(false);
    }
    else if (current && sound.state == RadioSnapshot::State::Finished)
    {
        // Auch ein Ende ohne Fortsetzung wird genau einmal verbraucht. Ein späterer Moduswechsel startet nichts.
        m_playGeneration = 0;
        if (m_repeatMode == RepeatMode::One) play();
        else if (m_shuffle) nextShuffle();
        else if (m_repeatMode == RepeatMode::All)
        {
            m_current = (m_current + 1) % m_count;
            play();
        }
        else if (m_folderSequence && m_current + 1 < m_count) { ++m_current; play(); }
    }
}

bool SdController::openBrowser()
{
    if (!m_tracks) return false;
    m_browserOpened = true;
    if (m_sd.snapshot().state == SdSnapshot::State::Ready) return navigate(m_path);
    m_waiting = true;
    return m_sd.check();
}

bool SdController::navigate(const char *path)
{
    if (!m_sd.browse(path)) return false;
    cancelFolder();
    m_browserOpened = true;
    if (path != m_path) stringutils::safeCopyUtf8(m_path, path);
    m_waiting = false;
    return true;
}

bool SdController::parent()
{
    if (!strcmp(m_path, "/")) return false;
    char path[256];
    SdDirectory::parent(m_path, path);
    return navigate(path);
}

bool SdController::select(uint32_t requestId, size_t index)
{
    SdFileEntry entry;
    const auto browser = m_sd.browser();
    if (!m_tracks || browser.requestId != requestId || !m_sd.entry(requestId, index, entry)) return false;
    if (entry.directory) return navigate(entry.path);
    if (!m_sd.copyTracks(requestId, m_tracks, SdDirectory::MAX_ENTRIES, m_count)) return false;
    cancelFolder();
    stopShuffle();
    m_folderSequence = false;
    m_mediaGeneration = browser.generation;
    for (size_t i = 0; i < m_count; ++i)
        if (!strcmp(m_tracks[i].path, entry.path)) { m_current = i; return play(); }
    m_count = m_current = 0;
    return false;
}

bool SdController::playFolder(uint32_t requestId, size_t index)
{
    SdFileEntry entry;
    if (!m_tracks || !m_sd.entry(requestId, index, entry) || !entry.directory) return false;
    const uint32_t pending = m_sd.browse(entry.path);
    if (!pending) return false;
    stringutils::safeCopyUtf8(m_path, entry.path);
    stopShuffle();
    m_folderRequest = pending;
    m_folderAudioGeneration = m_audio.snapshot().generation;
    m_folderState = FolderState::Loading;
    m_folderSequence = false;
    return true;
}

void SdController::cancelFolder()
{
    m_folderRequest = 0;
    m_folderState = FolderState::None;
}

bool SdController::play()
{
    const auto *track = selected();
    if (!track || !m_sd.mediaValid(m_mediaGeneration) || !m_audio.startFile(track->path, m_mediaGeneration)) return false;
    m_playGeneration = m_audio.snapshot().generation;
    return true;
}

bool SdController::request(Action action)
{
    const auto sound = m_audio.snapshot();
    const bool pending = m_folderRequest != 0;
    if (action == Action::Pause)
        return !pending && sound.source == RadioSnapshot::Source::File &&
               (sound.state == RadioSnapshot::State::Playing || sound.state == RadioSnapshot::State::Paused) &&
               m_audio.request(RadioService::Command::Pause);
    // Eine Zufallssuche, deren Fund sofort starten soll, gilt wie ein ausstehender Ordnerstart.
    const bool searching = m_shuffle && m_shuffleStart;
    cancelFolder();
    if (action == Action::Stop)
    {
        m_repeatMode = RepeatMode::Off;
        stopShuffle();
        return sound.source == RadioSnapshot::Source::File ? m_audio.request(RadioService::Command::Stop) : pending || searching;
    }
    if (action == Action::PlayPause)
    {
        if (pending) { m_repeatMode = RepeatMode::Off; return true; }
        if (searching) { stopShuffle(); return true; }
        if (sound.source == RadioSnapshot::Source::File)
        {
            if (sound.state == RadioSnapshot::State::Playing || sound.state == RadioSnapshot::State::Paused)
                return m_audio.request(RadioService::Command::Pause);
            if (sound.state == RadioSnapshot::State::Changing || sound.state == RadioSnapshot::State::Connecting || sound.state == RadioSnapshot::State::Buffering)
            {
                m_repeatMode = RepeatMode::Off;
                stopShuffle();
                return m_audio.request(RadioService::Command::Stop);
            }
        }
        return play();
    }
    if (m_shuffle)
    {
        // Weiter geht im Verlauf vor oder zu einem neuen Zufallstitel, zurück bleibt am Anfang des Verlaufs beim ersten Titel.
        if (action == Action::Next) return nextShuffle();
        if (!m_count) return false;
        if (m_current) --m_current;
        return play();
    }
    if (!m_count || !m_sd.mediaValid(m_mediaGeneration)) return false;
    m_current = (m_current + m_count + (action == Action::Next ? 1 : -1)) % m_count;
    return play();
}

bool SdController::setRepeatMode(RepeatMode mode)
{
    if (mode != RepeatMode::Off && mode != RepeatMode::One && mode != RepeatMode::All) return false;
    m_repeatMode = mode;
    return true;
}

bool SdController::setShuffle(bool enabled)
{
    if (!enabled)
    {
        stopShuffle();
        return true;
    }
    if (m_shuffle) return true;
    const auto card = m_sd.snapshot();
    if (!m_tracks || card.state != SdSnapshot::State::Ready || !m_sd.mediaValid(card.generation)) return false;
    cancelFolder();
    m_folderSequence = false;
    m_shuffle = true;
    m_shuffleFailures = 0;
    // Der Verlauf beginnt neu. Ein laufender Titel spielt weiter, bis der gefundene startet.
    m_count = m_current = 0;
    m_playGeneration = 0;
    m_mediaGeneration = card.generation;
    return requestShuffle(true);
}

bool SdController::requestShuffle(bool start)
{
    m_shuffleStart = m_shuffleStart || start;
    if (!m_shufflePick) m_shufflePick = m_sd.pickRandom();
    if (!m_shufflePick)
    {
        stopShuffle();
        m_folderState = FolderState::Error;
        return false;
    }
    if (m_shuffleStart) m_folderState = FolderState::Loading;
    return true;
}

void SdController::acceptShuffle(const SdRandomSnapshot &pick)
{
    if (!m_shuffle) return;
    if (pick.generation != m_mediaGeneration)
    {
        stopShuffle();
        return;
    }
    if (pick.state == SdRandomSnapshot::State::Found)
    {
        bool known = false;
        for (size_t i = 0; i < m_count && !known; ++i) known = !strcmp(m_tracks[i].path, pick.entry.path);
        m_shuffleNext = pick.entry;
        if (known && ++m_shuffleAttempts < MAX_SHUFFLE_ATTEMPTS)
        {
            m_shuffleNextState = ShuffleNext::Spare;
            requestShuffle(false);
            return;
        }
        m_shuffleNextState = ShuffleNext::Ready;
    }
    else if (pick.state == SdRandomSnapshot::State::NotFound && m_shuffleNextState == ShuffleNext::Spare)
        m_shuffleNextState = ShuffleNext::Ready;
    else
    {
        stopShuffle();
        m_folderState = pick.state == SdRandomSnapshot::State::NotFound ? FolderState::NoTracks : FolderState::Error;
        return;
    }
    m_shuffleAttempts = 0;
    if (m_shuffleStart) startShuffle();
}

void SdController::startShuffle()
{
    m_shuffleStart = false;
    m_shuffleNextState = ShuffleNext::None;
    if (m_folderState == FolderState::Loading) m_folderState = FolderState::None;
    size_t remove = m_count;
    for (size_t i = 0; i < m_count && remove == m_count; ++i)
        if (!strcmp(m_tracks[i].path, m_shuffleNext.path)) remove = i;
    if (remove == m_count && m_count == SdDirectory::MAX_ENTRIES) remove = 0;
    if (remove < m_count)
    {
        memmove(m_tracks + remove, m_tracks + remove + 1, (m_count - remove - 1) * sizeof(SdFileEntry));
        --m_count;
    }
    m_tracks[m_count] = m_shuffleNext;
    m_current = m_count++;
    if (!play()) skipShuffle();
}

bool SdController::nextShuffle()
{
    if (m_current + 1 < m_count)
    {
        ++m_current;
        return play();
    }
    if (m_shuffleNextState == ShuffleNext::Ready)
    {
        startShuffle();
        return true;
    }
    return requestShuffle(true);
}

void SdController::skipShuffle()
{
    if (++m_shuffleFailures >= MAX_SHUFFLE_FAILURES) stopShuffle();
    else nextShuffle();
}

void SdController::stopShuffle()
{
    if (m_shufflePick) m_sd.cancelRandom();
    if (m_shuffle && m_folderState == FolderState::Loading) m_folderState = FolderState::None;
    m_shuffle = m_shuffleStart = false;
    m_shufflePick = 0;
    m_shuffleNextState = ShuffleNext::None;
    m_shuffleAttempts = 0;
}

bool SdController::playGesture(bool held)
{
    if (!m_count || !m_sd.mediaValid(m_mediaGeneration)) return false;
    const auto sound = m_audio.snapshot();
    if (m_folderRequest || (sound.source == RadioSnapshot::Source::File &&
        (sound.state == RadioSnapshot::State::Playing || sound.state == RadioSnapshot::State::Changing ||
         sound.state == RadioSnapshot::State::Connecting || sound.state == RadioSnapshot::State::Buffering)))
        return setRepeatMode(held ? RepeatMode::All : m_repeatMode == RepeatMode::Off ? RepeatMode::One : RepeatMode::Off);
    if (sound.source == RadioSnapshot::Source::File && sound.state == RadioSnapshot::State::Paused)
    {
        if (!m_audio.request(RadioService::Command::Pause)) return false;
        if (held) m_repeatMode = RepeatMode::All;
        return true;
    }
    if (sound.source == RadioSnapshot::Source::File && sound.state == RadioSnapshot::State::Finished && m_current + 1 == m_count)
        m_current = 0;
    if (!play()) return false;
    m_repeatMode = held ? RepeatMode::All : RepeatMode::Off;
    return true;
}
