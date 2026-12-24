#pragma once

#include "Basic/AppContext.hpp"
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Helper/KeyBoard.hpp>

namespace mentor::tui
{

inline ftxui::Element renderErrorPage(const AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;
    return vbox(wrappedtext(ac.error_info) | bold, separator(), wrappedtext("按回车键继续")) |
           border | center;
}

inline bool handleErrorPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (exftxui::isKeyConfirm(e))
    {
        if (ac.error_on_click)
            ac.error_on_click();
        return true;
    }
    return false;
}

} // namespace mentor::tui
