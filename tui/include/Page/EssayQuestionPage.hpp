#pragma once

#include "Basic/AppContext.hpp"
#include <exftxui/Element/WrappedText.hpp>
#include <ftxui/component/event.hpp>

namespace mentor::tui
{

inline ftxui::Element renderEssayQuestionPage(const AppContext &) noexcept
{
    return exftxui::wrappedtext("essay_question");
}

inline bool handleEssayQuestionPageEvent(AppContext &, const ftxui::Event &) noexcept
{
    return false;
}

} // namespace mentor::tui
