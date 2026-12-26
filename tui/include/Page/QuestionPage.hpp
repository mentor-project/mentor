#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/Layout.hpp"
#include "Component/ChoiceQuestion.hpp"
#include "Component/EssayQuestion.hpp"
#include "Driver/Question.hpp"
#include "Event/SubmitAnswer.hpp"
#include "Response/CheckResult.hpp"
#include <exftxui/Component/Input.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Event/Input.hpp>
#include <exftxui/Helper/KeyBoard.hpp>

namespace mentor::tui
{

inline ftxui::Element renderQuestionPage(AppContext &ac) noexcept
{
    const auto &question_state  = ac.question_state;
    const auto &common_question = question_state.cqv;

    assert(!common_question.empty(), "question can not be empty!");

    using namespace ftxui;
    using namespace exftxui;

    auto header = vbox({hbox({wrappedtext("第 " + std::to_string(ac.cur_question_idx + 1) + " 题") | bold,
                              wrappedtext("   分值 " + std::to_string(common_question.score)) | dim}),
                        wrappedtext("")});

    ftxui::Elements question_panel;
    if (ac.kernel.is<ChoiceQuestionView>(ac.cur_question_handle))
        question_panel = renderChoiceQuestionPanel(ac);
    else if (ac.kernel.is<EssayQuestionView>(ac.cur_question_handle))
        question_panel = renderEssayQuestionPanel(ac);

    Elements body;
    body.push_back(header);
    body.insert(body.end(), question_panel.begin(), question_panel.end());

    auto scroll_area = vbox(std::move(body)) |
                       focusPositionRelative(0.0f, question_state.scroll_y) | vscroll_indicator | yframe | flex;

    ftxui::Element nav_bar;

    if (ac.tinfo.mode == TestMode::test)
        nav_bar = wrappedtext(nav_hint_test) | dim;
    else if (ac.tinfo.mode == TestMode::practice)
        nav_bar = wrappedtext(nav_hint_practice) | dim;
    else
        unreachable("mode unspecified?");

    return vbox({
               scroll_area,
               separator(),
               nav_bar,
           }) |
           border | size(WIDTH, EQUAL, page_width) | center;
}

inline bool handleQuestionPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &question_state = ac.question_state;

    constexpr float step = scroll_step;
    if (e.is_mouse())
    {
        auto &mouse = exftxui::getMouse(e);
        if (mouse.button == ftxui::Mouse::WheelUp)
        {
            question_state.scroll_y = std::max(0.0f, question_state.scroll_y - step);
            return true;
        }
        if (mouse.button == ftxui::Mouse::WheelDown)
        {
            question_state.scroll_y = std::min(1.0f, question_state.scroll_y + step);
            return true;
        }
    }

    if (ac.tinfo.mode == TestMode::test)
    {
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
    }

    if (ac.kernel.is<ChoiceQuestionView>(ac.cur_question_handle))
        return handleChoiceQuestionPanelEvent(ac, e);

    if (ac.kernel.is<EssayQuestionView>(ac.cur_question_handle))
        return handleEssayQuestionPanelEvent(ac, e);

    unreachable("what is kind of question?");
    return false;
}

} // namespace mentor::tui
