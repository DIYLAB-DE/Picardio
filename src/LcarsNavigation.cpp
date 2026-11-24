#include "LcarsCanvas.h"
#include "LcarsTheme.h"
#include <cstdio>

void LcarsCanvas::mainNavigation(Section active, Language language)
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    constexpr UiText labels[] = {UiText::RailHome, UiText::TitleRadio, UiText::RailSd, UiText::RailControls};
    constexpr uint32_t colors[] = {PEACH, LILAC, BLUE, ROSE};
    for (unsigned i = 0; i < 4; ++i)
    {
        const auto &rect = RAIL[i];
        navigation(rect, i == static_cast<unsigned>(active), colors[i]);
        text(I18n::text(labels[i], language), UiAssets::Font::Label, rect.x + rect.w - 5,
             rect.y + rect.h - 5, BACKGROUND, lgfx::textdatum_t::bottom_right);
    }
    surface().fillRect(FOOT.x, FOOT.y, FOOT.w, FOOT.h, BACKGROUND);
    corner(FOOT, 30, Corner::BottomLeft, LILAC);
}

void LcarsCanvas::pager(unsigned page, unsigned pages, const char *status)
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    surface().fillRect(LIST_PAGER.x, LIST_PAGER.y, LIST_PAGER.w, LIST_PAGER.h, BACKGROUND);
    button(PAGE_PREVIOUS, UiAssets::Icon::Up, BUTTON, pages > 1 ? TEXT : DIM);
    button(PAGE_NEXT, UiAssets::Icon::Down, BUTTON, pages > 1 ? TEXT : DIM);
    char number[24], fitted[160];
    std::snprintf(number, sizeof(number), "%u/%u", page + 1, pages);
    text(number, UiAssets::Font::Label, PAGE_INFO.x + PAGE_INFO.w / 2, PAGE_INFO.y + PAGE_INFO.h / 2 - 11, PEACH, lgfx::textdatum_t::middle_center);
    fit(status, fitted, UiAssets::Font::Small, PAGE_INFO.w);
    text(fitted, UiAssets::Font::Small, PAGE_INFO.x + PAGE_INFO.w / 2, PAGE_INFO.y + PAGE_INFO.h / 2 + 6, DIM, lgfx::textdatum_t::top_center);
}
