#pragma once

#include "Base/Event/Event.hpp"
#include "Base/Event/Response.hpp"
#include "Base/Protocol/Model.hpp"
#include "Basic/AppContext.hpp"
#include "Basic/Layout.hpp"
#include "Driver/Question.hpp"
#include "Event/SubmitAnswer.hpp"
#include "Response/CheckResult.hpp"
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Event/OptionList.hpp>

namespace mentor::tui
{

inline ftxui::Element renderChoiceQuestionPage(AppContext &ac)
{
    auto &state          = ac.choice_question_state;
    const auto &question = state.question;
    auto &correctness    = state.correctness;

    assert(question, "question can not be nullptr!");

    using namespace ftxui;
    using namespace exftxui;

    constexpr int width = 72;

    Elements body;
    body.push_back(hbox({wrappedtext("第 " + std::to_string(ac.cur_question_idx + 1) + " 题") | bold,
                         wrappedtext("   分值 " + std::to_string(question->score)) | dim}));
    body.push_back(wrappedtext(""));
    body.push_back(wrappedtext(question->stem) | bold);
    if (!question->hint.empty())
        body.push_back(wrappedtext(question->hint) | dim);
    body.push_back(separator());

    body.push_back(wrappedtext(question->isMultiple() ? "【多选题】" : "【单选题】") | color(Color::Yellow));

    body.push_back(renderOptionList(state.panel));
    body.push_back(separator());

    const bool is_test_mode = ac.tinfo->mode == TestMode::test;
    if (!is_test_mode && correctness >= 0.0f)
    {
        body.push_back(correctness == 1.0f
                           ? wrappedtext("✓ 回答正确") | color(Color::Green) | bold
                           : wrappedtext("✗ 回答错误") | color(Color::Red) | bold);
        if (correctness != 1.0f)
            body.push_back(wrappedtext("正确答案：" + question->formatAnswer()));
        if (!question->solution.empty())
        {
            body.push_back(separator());
            body.push_back(wrappedtext("解析") | bold);
            body.push_back(wrappedtext(question->solution) | dim);
        }
    }

    auto scroll_area = vbox(std::move(body)) | focusPositionRelative(0.0f, state.scroll_y) | vscroll_indicator | yframe | flex;

    auto nav_bar = wrappedtext(nav_hint) | dim;

    return vbox({
               scroll_area,
               separator(),
               nav_bar,
           }) |
           border | size(WIDTH, EQUAL, page_width) | center;
}

inline bool handleChoiceQuestionPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state          = ac.choice_question_state;
    const auto &question = state.question;
    auto &correctness    = state.correctness;

    assert(question, "question can not be nullptr!");

    constexpr float step = scroll_step;
    if (e.is_mouse())
    {
        auto &mouse = exftxui::getMouse(e);
        if (mouse.button == ftxui::Mouse::WheelUp)
        {
            state.scroll_y = std::max(0.0f, state.scroll_y - step);
            return true;
        }
        if (mouse.button == ftxui::Mouse::WheelDown)
        {
            state.scroll_y = std::min(1.0f, state.scroll_y + step);
            return true;
        }
    }

    if (exftxui::isKeyConfirm(e))
    {
        auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question_idx, state.panel.checkedMask());
        auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));

        if (response.type == ResponseType::correct)
        {
            correctness = 1.0f;
            return true;
        }
        else if (response.type == ResponseType::wrong)
        {
            auto result = response.payload.get<response::CheckResult *>();
            if (result)
                correctness = result->correctness;

            return true;
        }
        return true;
    }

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

    return exftxui::handleOptionListEvent(state.panel, e);
}

} // namespace mentor::tui
