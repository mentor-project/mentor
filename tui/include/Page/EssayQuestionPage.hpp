#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/Layout.hpp"
#include "Driver/Question.hpp"
#include <exftxui/Component/Input.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Event/Input.hpp>
#include <exftxui/Helper/KeyBoard.hpp>

namespace mentor::tui
{

inline ftxui::Element renderEssayQuestionPage(AppContext &ac) noexcept
{
    auto &state          = ac.essay_question_state;
    const auto &question = state.question;
    auto &correctness    = state.correctness;

    assert(question, "question can not be nullptr!");

    using namespace ftxui;
    using namespace exftxui;

    auto question_panel = vbox({
                              text("第 " + std::to_string(ac.cur_question_idx + 1) + " 题") | bold,
                              wrappedtext(question->stem),
                          });

    ac.place_holder_buffer = "第 " + std::to_string(state.inputs.size() + 1) + " 行";
    state.input.setPlaceholder(ac.place_holder_buffer);
    auto input_box = renderInput(state.input) | border;

    auto scroll_area = vbox({
                           question_panel,
                           separator(),
                           input_box,
                       }) |
                       focusPositionRelative(0.0f, state.scroll_y) | vscroll_indicator | yframe | flex;

    auto nav_bar = wrappedtext(nav_hint) | dim;

    return vbox({
               scroll_area,
               separator(),
               nav_bar,
           }) |
           border | size(WIDTH, EQUAL,page_width) | center;
}

inline bool handleEssayQuestionPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state          = ac.essay_question_state;
    constexpr float STEP = 0.05f;
    if (e == ftxui::Event::ArrowUp)
    {
        state.scroll_y = std::max(0.0f, state.scroll_y - STEP);
        return true;
    }
    if (e == ftxui::Event::ArrowDown)
    {
        state.scroll_y = std::min(1.0f, state.scroll_y + STEP);
        return true;
    }
    if (e.is_mouse())
    {
        const auto &mouse = exftxui::getMouse(e);
        if (mouse.button == ftxui::Mouse::WheelUp)
        {
            state.scroll_y = std::max(0.0f, state.scroll_y - STEP);
            return true;
        }
        if (mouse.button == ftxui::Mouse::WheelDown)
        {
            state.scroll_y = std::min(1.0f, state.scroll_y + STEP);
            return true;
        }
    }

    if (exftxui::isKeyConfirm(e))
        return true;

    if (e == ftxui::Event::F2)
    {
        loadPrevQuestion(ac);
        return true;
    }

    if (e == ftxui::Event::F3)
    {
        loadNextQuestion(ac);
        return true;
    }

    return exftxui::handleInputEvent(ac.essay_question_state.input, e);
}

} // namespace mentor::tui
