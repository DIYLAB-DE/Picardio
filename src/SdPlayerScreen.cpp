#include "SdPlayerScreen.h"
#include "LcarsTheme.h"
#include "StringUtils.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <esp_heap_caps.h>

namespace
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    using Font = UiAssets::Font;
    using Icon = UiAssets::Icon;
    using Datum = lgfx::textdatum_t;
    using State = RadioSnapshot::State;
    const char *leafName(const char *path)
    {
        const char *slash = strrchr(path, '/');
        return slash ? slash + 1 : path;
    }
}

void SdPlayerScreen::begin()
{
    if (!m_coverPixels) m_coverPixels = static_cast<uint16_t *>(heap_caps_malloc(CoverImage::SIZE * CoverImage::SIZE * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    Serial.printf("SD COVER ui=%u\n", m_coverPixels != nullptr);
}

SdPlayerScreen::~SdPlayerScreen() { free(m_coverPixels); }

void SdPlayerScreen::show(const RadioSnapshot &sound, Language language)
{
    m_files = false;
    m_force = true;
    refresh(sound, language);
}

void SdPlayerScreen::header()
{
    m_canvas.surface().fillRect(HEADER.x, HEADER.y, HEADER.w, HEADER.h, BACKGROUND);
    m_canvas.text(label(m_files ? UiText::TitleFiles : UiText::TitleSdPlayer), Font::Heading, CONTENT_LEFT,
                  m_files ? 44 : HEADER_TITLE_Y, PEACH, Datum::middle_left);
    if (!m_files)
    {
        m_canvas.icon(Icon::Volume, HEADER_VOLUME.x + 1, 33, m_sound.volume ? BLUE : DIM, BACKGROUND);
        char level[8];
        std::snprintf(level, sizeof(level), "%u", m_sound.volume);
        m_canvas.text(level, Font::Small, CONTENT_RIGHT, 45, BLUE, Datum::middle_right);
    }
}

void SdPlayerScreen::fileTools()
{
    m_canvas.surface().fillRect(LIST_TOOLS.x, LIST_TOOLS.y, LIST_TOOLS.w, LIST_TOOLS.h, BACKGROUND);
    const bool root = !strcmp(m_controller.browsePath(), "/");
    const auto &rect = PARENT_FOLDER_TOUCH;
    m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, root ? BUTTON : LILAC);
    m_canvas.text(label(UiText::ParentFolder), Font::Label, rect.x + rect.w / 2, rect.y + rect.h / 2,
                  root ? DIM : BACKGROUND, Datum::middle_center);
    char first[160], second[160];
    // Der aktuelle Ordner bleibt nahe bei HOCH lesbar, lange Namen werden auf zwei Zeilen gekürzt.
    const char *path = m_controller.browsePath();
    m_canvas.wrap(root ? path : leafName(path), first, second, Font::Small, FOLDER_PATH.w);
    m_canvas.text(first, Font::Small, FOLDER_PATH.x, 76, PEACH);
    m_canvas.text(second, Font::Small, FOLDER_PATH.x, 92, DIM);
}

UiText SdPlayerScreen::stateText() const
{
    if (!m_controller.ready() || m_sound.state == State::Unavailable) return UiText::ServiceError;
    if (m_card.state == SdSnapshot::State::Starting || m_card.state == SdSnapshot::State::Checking) return UiText::SdChecking;
    if (m_card.state != SdSnapshot::State::Ready) return UiText::SdUnavailable;
    switch (m_folderState)
    {
    case SdController::FolderState::Loading: return UiText::FolderLoading;
    case SdController::FolderState::Subfolders:
    case SdController::FolderState::Empty: return UiText::FolderEmpty;
    case SdController::FolderState::Error: return UiText::SdReadError;
    case SdController::FolderState::Limited: return UiText::BrowserLimited;
    case SdController::FolderState::NoTracks: return UiText::NoTracks;
    default: break;
    }
    if (m_sound.source == RadioSnapshot::Source::Greeting) return UiText::Greeting;
    if (m_sound.source != RadioSnapshot::Source::File)
        return m_sound.state == State::Playing ? UiText::RadioActive : m_count ? UiText::FileStopped : UiText::PlayerReady;
    switch (m_sound.state)
    {
    case State::Changing:
    case State::Connecting:
    case State::Buffering: return UiText::FileLoading;
    case State::Playing: return UiText::RadioPlaying;
    case State::Paused: return UiText::Pause;
    case State::Finished: return UiText::FileFinished;
    case State::Error: return UiText::FileError;
    case State::Unavailable: return UiText::ServiceError;
    default: return m_count ? UiText::FileStopped : UiText::PlayerReady;
    }
}

void SdPlayerScreen::status()
{
    m_canvas.surface().fillRect(STATUS_AREA.x, STATUS_AREA.y, STATUS_AREA.w, STATUS_AREA.h, BACKGROUND);
    char count[20], text[160];
    std::snprintf(count, sizeof(count), "%02u / %02u", static_cast<unsigned>(m_count ? m_current + 1 : 0), static_cast<unsigned>(m_count));
    m_canvas.text(count, Font::Small, CONTENT_LEFT, 71, BLUE);
    m_canvas.fit(label(stateText()), text, Font::Small, STATUS_AREA.w - 60);
    m_canvas.text(text, Font::Small, CONTENT_RIGHT, 71, PEACH, Datum::top_right);
}

void SdPlayerScreen::info()
{
    m_canvas.surface().fillRect(SD_INFO.x, SD_INFO.y, SD_INFO.w, SD_INFO.h, BACKGROUND);
    char first[160], second[160];
    if (m_folderState == SdController::FolderState::Subfolders || m_folderState == SdController::FolderState::Empty)
    {
        const bool subfolders = m_folderState == SdController::FolderState::Subfolders;
        m_canvas.wrap(label(subfolders ? UiText::NoDirectTracks : UiText::BrowserEmpty), first, second, Font::Body, SD_INFO.w);
        m_canvas.text(first, Font::Body, CONTENT_LEFT, 90, PEACH);
        m_canvas.text(second, Font::Body, CONTENT_LEFT, 110, PEACH);
        m_canvas.wrap(label(subfolders ? UiText::OpenSubfolder : UiText::SelectFile), first, second, Font::Small, SD_INFO.w);
        m_canvas.text(first, Font::Small, CONTENT_LEFT, 142, DIM);
        m_canvas.text(second, Font::Small, CONTENT_LEFT, 156, DIM);
        return;
    }
    const bool file = m_sound.source == RadioSnapshot::Source::File && m_sound.filePath[0];
    const char *path = file ? m_sound.filePath : m_selectedPath;
    const char *title = file && m_sound.title[0] ? m_sound.title : path[0] ? leafName(path) : label(UiText::SelectMusic);
    cover();
    m_canvas.wrap(title, first, second, Font::Body, SD_DETAILS.w);
    m_canvas.text(first, Font::Body, SD_DETAILS.x, 90, PEACH);
    m_canvas.text(second, Font::Body, SD_DETAILS.x, 110, PEACH);
    char parent[256];
    SdDirectory::parent(path, parent);
    const char *detail = file && m_sound.artist[0] ? m_sound.artist : path[0] ? parent : "";
    m_canvas.wrap(detail, first, second, Font::Small, SD_DETAILS.w);
    m_canvas.text(first, Font::Small, SD_DETAILS.x, 142, DIM);
    m_canvas.text(second, Font::Small, SD_DETAILS.x, 156, DIM);
}

void SdPlayerScreen::cover()
{
    static_assert(SD_COVER.w == CoverImage::SIZE && SD_COVER.h == CoverImage::SIZE, "Coverfeld und Puffer müssen zusammenpassen");
    if (m_cover.state == SdCoverFrame::State::Ready && m_coverPixels)
    {
        // readPixel liefert native RGB565-Werte. Der typisierte Aufruf erhält ihre Bytefolge unabhängig vom Sprite-Zustand.
        m_canvas.surface().pushImage(SD_COVER.x, SD_COVER.y, SD_COVER.w, SD_COVER.h,
                                     reinterpret_cast<const lgfx::rgb565_t *>(m_coverPixels));
    }
    else
    {
        m_canvas.surface().fillSmoothRoundRect(SD_COVER.x, SD_COVER.y, SD_COVER.w, SD_COVER.h, ELEMENT_RADIUS, BUTTON);
        static_assert(UiAssets::COVER_SYMBOL_SIZE <= SD_COVER.w && UiAssets::COVER_SYMBOL_SIZE <= 48, "Covermotiv muss über der Beschriftung bleiben");
        m_canvas.coverSymbol(SD_COVER.x + (SD_COVER.w - UiAssets::COVER_SYMBOL_SIZE) / 2, SD_COVER.y);
        char text[160];
        m_canvas.fit(label(m_cover.state == SdCoverFrame::State::Loading ? UiText::CoverLoading : UiText::CoverMissing), text, Font::Small, SD_COVER.w - 4);
        m_canvas.text(text, Font::Small, SD_COVER.x + SD_COVER.w / 2, SD_COVER.y + 48, TEXT, Datum::top_center);
    }
}

void SdPlayerScreen::progress()
{
    m_canvas.surface().fillRect(SD_PROGRESS.x, SD_PROGRESS.y, SD_PROGRESS.w, SD_PROGRESS.h, BACKGROUND);
    const bool file = m_sound.source == RadioSnapshot::Source::File;
    const uint32_t elapsed = file ? m_sound.elapsed : 0, duration = file ? m_sound.duration : 0;
    char time[32];
    std::snprintf(time, sizeof(time), "%lu:%02lu", static_cast<unsigned long>(elapsed / 60), static_cast<unsigned long>(elapsed % 60));
    m_canvas.text(time, Font::Small, CONTENT_LEFT, 179, BLUE);
    if (duration) std::snprintf(time, sizeof(time), "%lu:%02lu", static_cast<unsigned long>(duration / 60), static_cast<unsigned long>(duration % 60));
    else stringutils::safeCopyUtf8(time, "--:--");
    m_canvas.text(time, Font::Small, CONTENT_RIGHT, 179, DIM, Datum::top_right);
    m_canvas.surface().fillSmoothRoundRect(SD_PROGRESS.x, 199, SD_PROGRESS.w, 6, 3, INACTIVE);
    const unsigned width = duration ? static_cast<uint64_t>(std::min(elapsed, duration)) * SD_PROGRESS.w / duration : 0;
    if (width >= 6) m_canvas.surface().fillSmoothRoundRect(SD_PROGRESS.x, 199, width, 6, 3, BLUE);
}

void SdPlayerScreen::transport(const RadioSnapshot &sound, bool repeatControls)
{
    if (!repeatControls)
    {
        Icon middle = Icon::Play;
        if (sound.source == RadioSnapshot::Source::File)
        {
            if (sound.state == State::Playing) middle = Icon::Pause;
            else if (sound.state == State::Changing || sound.state == State::Connecting || sound.state == State::Buffering) middle = Icon::Stop;
        }
        if (m_controller.folderState() == SdController::FolderState::Loading) middle = Icon::Stop;
        m_canvas.button(TRANSPORT[0], Icon::Previous, BUTTON, TEXT);
        m_canvas.button(TRANSPORT[1], middle, APRICOT, BACKGROUND);
        m_canvas.button(TRANSPORT[2], Icon::Next, BUTTON, TEXT);
        return;
    }
    const auto mode = m_controller.repeatMode();
    const bool active = sound.source == RadioSnapshot::Source::File &&
                        (sound.state == State::Changing || sound.state == State::Connecting || sound.state == State::Buffering ||
                         sound.state == State::Playing || sound.state == State::Paused || sound.state == State::Finished);
    m_canvas.button(TRANSPORT[0], Icon::Previous, BUTTON, TEXT);
    uint32_t playColor = BACKGROUND;
    if (active && mode == SdController::RepeatMode::One) playColor = SD_REPEAT_ONE;
    else if (active && mode == SdController::RepeatMode::All) playColor = SD_REPEAT_ALL;
    m_canvas.button(TRANSPORT[1], Icon::Play, APRICOT, playColor);
    m_canvas.button(TRANSPORT[2], Icon::Next, BUTTON, TEXT);
}

void SdPlayerScreen::pause()
{
    const bool available = m_sound.source == RadioSnapshot::Source::File && (m_sound.state == State::Playing || m_sound.state == State::Paused);
    m_canvas.button(SD_PAUSE, Icon::Pause, m_sound.source == RadioSnapshot::Source::File && m_sound.state == State::Paused ? LILAC : BUTTON,
                    available ? TEXT : DIM);
}

void SdPlayerScreen::shuffleKey()
{
    const bool available = m_shuffle || (m_controller.ready() && m_card.state == SdSnapshot::State::Ready);
    m_canvas.button(SD_SHUFFLE, Icon::Shuffle, m_shuffle ? LILAC : BUTTON, m_shuffle ? BACKGROUND : available ? TEXT : DIM);
}

void SdPlayerScreen::files()
{
    m_canvas.surface().fillRect(LIST_AREA.x, LIST_AREA.y, LIST_AREA.w, LIST_AREA.h, BACKGROUND);
    for (int row = 0; row < LIST_ROWS && m_page * LIST_ROWS + row < m_browser.count; ++row)
    {
        SdFileEntry entry;
        if (!m_sd.entry(m_browser.requestId, m_page * LIST_ROWS + row, entry)) continue;
        const auto &rect = LIST_ROW[row];
        if (entry.directory)
        {
            const auto &open = FOLDER_OPEN[row];
            m_canvas.surface().fillSmoothRoundRect(open.x, open.y, open.w, open.h, ELEMENT_RADIUS, BUTTON);
            m_canvas.icon(Icon::Folder, open.x + 5, open.y + 1, PEACH, BUTTON);
            m_canvas.text(label(UiText::OpenFolder), Font::Small, open.x + 35, open.y + 5, PEACH);
            char name[160];
            m_canvas.fit(entry.name, name, Font::Body, open.w - 12);
            m_canvas.text(name, Font::Body, open.x + 6, open.y + 25, TEXT);
            m_canvas.button(FOLDER_PLAY[row], Icon::Play, APRICOT, BACKGROUND);
            continue;
        }
        const bool playing = m_sound.source == RadioSnapshot::Source::File && m_sound.state == State::Playing && !strcmp(m_sound.filePath, entry.path);
        const uint32_t background = playing ? LILAC : BUTTON, color = playing ? BACKGROUND : PEACH;
        m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, background);
        m_canvas.icon(Icon::Play, rect.x + 5, rect.y + 10, color, background);
        char first[160], second[160];
        m_canvas.wrap(entry.name, first, second, Font::Body, rect.w - 38);
        m_canvas.text(first, Font::Body, rect.x + 34, rect.y + 4, color);
        m_canvas.text(second, Font::Body, rect.x + 34, rect.y + 24, color);
    }
    if (!m_browser.count)
    {
        const UiText message = !m_controller.ready() || m_card.state != SdSnapshot::State::Ready ? stateText() : m_browser.state == SdDirectory::State::Loading ? UiText::SdChecking : m_browser.state == SdDirectory::State::Error ? UiText::SdReadError : m_browser.state == SdDirectory::State::Limit ? UiText::BrowserLimited : UiText::BrowserEmpty;
        char first[160], second[160];
        m_canvas.wrap(label(message), first, second, Font::Body, LIST_AREA.w);
        if (!second[0] && (m_card.state == SdSnapshot::State::Unavailable || m_card.state == SdSnapshot::State::ReadError || m_browser.state == SdDirectory::State::Error))
            m_canvas.fit(label(UiText::SdRetry), second, Font::Body, LIST_AREA.w);
        m_canvas.text(first, Font::Body, CONTENT_LEFT, 142, TEXT);
        m_canvas.text(second, Font::Body, CONTENT_LEFT, 162, DIM);
    }
}

void SdPlayerScreen::footer()
{
    const unsigned pages = std::max(1u, (m_browser.count + LIST_ROWS - 1u) / LIST_ROWS);
    m_page = std::min(m_page, pages - 1);
    const UiText message = m_browser.state == SdDirectory::State::Loading ? UiText::SdChecking :
                           m_browser.state == SdDirectory::State::Limit ? UiText::BrowserLimited :
                           m_browser.skipped ? UiText::BrowserSkipped : stateText();
    m_canvas.pager(m_page, pages, label(message));
}

void SdPlayerScreen::draw()
{
    m_canvas.frame();
    header();
    m_canvas.mainNavigation(LcarsCanvas::Section::Sd, m_language);
    if (m_files) { fileTools(); footer(); files(); }
    else
    {
        status(); info(); progress(); transport(m_sound, true);
        m_canvas.surface().fillSmoothRoundRect(SD_FILES.x, SD_FILES.y, SD_FILES.w, SD_FILES.h, ELEMENT_RADIUS, LILAC);
        m_canvas.text(label(UiText::TitleFiles), Font::Label, SD_FILES.x + SD_FILES.w / 2,
                      SD_FILES.y + SD_FILES.h / 2, BACKGROUND, Datum::middle_center);
        shuffleKey();
        pause();
        m_canvas.button(SD_STOP, Icon::Stop, BUTTON, TEXT);
    }
    m_canvas.flush(SCREEN);
}

void SdPlayerScreen::openFiles()
{
    m_controller.openBrowser();
    m_files = true;
    m_page = 0;
    m_force = true;
    refresh(m_sound, m_language);
}

void SdPlayerScreen::page(int direction)
{
    const unsigned pages = std::max(1u, (m_browser.count + LIST_ROWS - 1u) / LIST_ROWS);
    m_page = (m_page + pages + direction) % pages;
    footer(); files();
    m_canvas.flush(LIST_PAGER); m_canvas.flush(LIST_AREA);
}

SdPlayerScreen::Navigation SdPlayerScreen::touch(const TouchGesture::Event &event)
{
    if (event.kind == TouchGesture::Kind::None) return Navigation::None;
    const auto hit = [&](const Rect &rect) { return rect.contains(event.origin.x, event.origin.y); };
    if (event.kind != TouchGesture::Kind::Tap)
    {
        if (event.origin.x >= CONTENT_LEFT)
        {
            if (m_files) page(event.kind == TouchGesture::Kind::Up ? 1 : -1);
            else if (event.origin.y >= 68 && event.origin.y < 212) openFiles();
        }
        return Navigation::None;
    }
    if (m_files)
    {
        if (hit(PARENT_FOLDER_TOUCH)) { if (!m_controller.parent()) return Navigation::None; m_page = 0; refresh(m_sound, m_language); }
        else if (hit(PAGE_PREVIOUS)) page(-1);
        else if (hit(PAGE_NEXT)) page(1);
        else if (hit(LIST_AREA) && (m_card.state != SdSnapshot::State::Ready || m_browser.state == SdDirectory::State::Error)) openFiles();
        else
        {
            for (int row = 0; row < LIST_ROWS; ++row)
                if (hit(LIST_ROW[row]))
                {
                    SdFileEntry entry;
                    const size_t index = m_page * LIST_ROWS + row;
                    if (!m_sd.entry(m_browser.requestId, index, entry)) return Navigation::None;
                    const bool folderPlay = entry.directory && hit(FOLDER_PLAY[row]);
                    if (entry.directory && !folderPlay && !hit(FOLDER_OPEN[row])) return Navigation::None;
                    if (folderPlay ? m_controller.playFolder(m_browser.requestId, index) : m_controller.select(m_browser.requestId, index))
                    {
                        m_files = entry.directory && !folderPlay;
                        m_page = 0;
                        m_force = !m_files;
                        refresh(m_sound, m_language);
                        return Navigation::Handled;
                    }
                    return Navigation::None;
                }
            return Navigation::None;
        }
        return Navigation::Handled;
    }
    if (hit(HEADER_VOLUME)) return Navigation::Controls;
    if (hit(SD_FILES)) openFiles();
    else if (hit(SD_SHUFFLE))
    {
        m_controller.setShuffle(!m_controller.shuffle());
        refresh(m_sound, m_language);
    }
    else if (hit(SD_PAUSE)) m_controller.request(SdController::Action::Pause);
    else if (hit(SD_STOP)) m_controller.request(SdController::Action::Stop);
    else if (hit(TRANSPORT[0])) m_controller.request(SdController::Action::Previous);
    else if (hit(TRANSPORT[1]))
    {
        m_controller.playGesture(event.heldMs >= 800);
        refresh(m_sound, m_language);
    }
    else if (hit(TRANSPORT[2])) m_controller.request(SdController::Action::Next);
    else return Navigation::None;
    return Navigation::Handled;
}

void SdPlayerScreen::refresh(const RadioSnapshot &sound, Language language)
{
    const auto card = m_sd.snapshot();
    const auto browser = m_sd.browser();
    auto cover = m_sd.cover();
    if (!m_coverPixels || sound.source != RadioSnapshot::Source::File || !sound.filePath[0] ||
        cover.playback != sound.generation || cover.media != sound.mediaGeneration || card.state != SdSnapshot::State::Ready)
        cover = {};
    if (cover.state == SdCoverFrame::State::Ready && (cover.id != m_cover.id || cover.revision != m_cover.revision || m_cover.state != SdCoverFrame::State::Ready) && !m_sd.copyCover(cover.id, cover.revision, m_coverPixels))
    {
        cover.state = SdCoverFrame::State::Loading;
        cover.id = 0;
    }
    const bool coverChanged = cover.id != m_cover.id || cover.revision != m_cover.revision || cover.state != m_cover.state;
    const auto *selected = m_controller.selected();
    const char *path = selected ? selected->path : "";
    const bool selectionChanged = strcmp(path, m_selectedPath) || m_count != m_controller.count() || m_current != m_controller.current();
    const bool stateChanged = sound.state != m_sound.state || sound.source != m_sound.source || sound.generation != m_sound.generation || card.state != m_card.state || card.generation != m_card.generation || m_folderState != m_controller.folderState();
    const bool infoChanged = selectionChanged || strcmp(sound.filePath, m_sound.filePath) || strcmp(sound.title, m_sound.title) || strcmp(sound.artist, m_sound.artist);
    const bool progressChanged = sound.elapsed != m_sound.elapsed || sound.duration != m_sound.duration;
    const bool volumeChanged = sound.volume != m_sound.volume;
    const bool repeatChanged = m_repeatMode != m_controller.repeatMode();
    const bool shuffleChanged = m_shuffle != m_controller.shuffle();
    const bool browserChanged = browser.requestId != m_browser.requestId || browser.generation != m_browser.generation || browser.state != m_browser.state || browser.count != m_browser.count;
    const bool full = m_force || language != m_language;
    m_force = false;
    m_sound = sound; m_card = card; m_browser = browser; m_language = language;
    m_cover = cover;
    m_folderState = m_controller.folderState();
    m_repeatMode = m_controller.repeatMode();
    m_shuffle = m_controller.shuffle();
    m_count = m_controller.count(); m_current = m_controller.current();
    stringutils::safeCopyUtf8(m_selectedPath, path);
    if (full) { draw(); return; }
    if (volumeChanged && !m_files) { header(); m_canvas.flush(HEADER); }
    if (m_files)
    {
        if (browserChanged || stateChanged)
        {
            fileTools(); footer(); files();
            m_canvas.flush(LIST_TOOLS); m_canvas.flush(LIST_AREA); m_canvas.flush(LIST_PAGER);
        }
    }
    else
    {
        if (stateChanged || selectionChanged) { status(); transport(sound, true); pause(); m_canvas.flush(STATUS_AREA); m_canvas.flush(TRANSPORT_AREA); m_canvas.flush(SD_PAUSE); }
        if (stateChanged || shuffleChanged) { shuffleKey(); m_canvas.flush(SD_SHUFFLE); }
        if (infoChanged || stateChanged || coverChanged) { info(); m_canvas.flush(SD_INFO); }
        if (progressChanged || stateChanged) { progress(); m_canvas.flush(SD_PROGRESS); }
        if (repeatChanged && !stateChanged && !selectionChanged) { transport(sound, true); m_canvas.flush(TRANSPORT_AREA); }
    }
}
