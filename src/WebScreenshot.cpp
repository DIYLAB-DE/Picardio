#include "WebScreenshot.h"
#include <esp_heap_caps.h>
#include <cstdlib>
#include <cstring>

WebScreenshot::~WebScreenshot() { free(m_frame); }

bool WebScreenshot::begin()
{
    if (m_frame) return true;
    m_frame = static_cast<uint8_t *>(heap_caps_malloc(FRAME_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (m_frame) m_state.store(State::Idle);
    return m_frame != nullptr;
}

bool WebScreenshot::request(uint32_t now)
{
    State expected = State::Idle;
    if (!m_state.compare_exchange_strong(expected, State::Requested)) return false;
    m_started = now;
    return true;
}

void WebScreenshot::poll(const void *frame)
{
    State expected = State::Requested;
    if (!m_state.compare_exchange_strong(expected, State::Copying)) return;
    if (frame) std::memcpy(m_frame, frame, FRAME_BYTES);
    expected = State::Copying;
    if (!m_state.compare_exchange_strong(expected, frame ? State::Ready : State::Failed))
        m_state.store(State::Idle); // Ein abgebrochener HTTP-Auftrag kann keinen neuen Pufferbesitzer überholen.
}

void WebScreenshot::release()
{
    State expected = m_state.load();
    for (;;)
    {
        if (expected == State::Idle || expected == State::Unavailable || expected == State::Cancelled) return;
        const State target = expected == State::Copying ? State::Cancelled : State::Idle;
        if (m_state.compare_exchange_weak(expected, target)) return;
    }
}
