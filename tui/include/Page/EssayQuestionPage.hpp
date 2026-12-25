#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/Layout.hpp"
#include "Driver/Question.hpp"
#include "Event/SubmitAnswer.hpp"
#include "Response/CheckResult.hpp"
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
    auto &correct_count    = state.correct_count;

    assert(question, "question can not be nullptr!");

    using namespace ftxui;
    using namespace exftxui;

    std::string stem = question->stem;
    if (correct_count == question->answers.size())
    {
        for (const auto &line : question->answers)
            stem += '\n' + line;
    }

    auto question_panel = vbox({
        hbox({wrappedtext("第 " + std::to_string(ac.cur_question_idx + 1) + " 题") | bold,
              wrappedtext("   分值 " + std::to_string(question->score)) | dim}),
        wrappedtext(""),
        wrappedtext(stem),
    });

    ac.place_holder_buffer = "第 " + std::to_string(state.inputs.size() + 1) + " 行";
    state.input.setPlaceholder(ac.place_holder_buffer);
    auto input_box = renderInput(state.input) | border;

    Elements body;
    body.push_back(question_panel);
    body.push_back(separator());
    if (correct_count != question->answers.size())
        body.push_back(input_box);

    const bool is_test_mode = ac.tinfo->mode == TestMode::test;
    if (!is_test_mode)
    {
        if (correct_count == question->answers.size())
        {
            body.push_back(wrappedtext("✓ 回答正确") | color(Color::Green) | bold);
            if (!question->solution.empty())
            {
                body.push_back(separator());
                body.push_back(wrappedtext("解析") | bold);
                body.push_back(wrappedtext(question->solution) | dim);
            }
        }
        else if (state.is_last_wrong)
        {
            body.push_back(wrappedtext("✗ 回答错误，请重试") | color(Color::Red) | bold);
            body.push_back(wrappedtext("正确答案：" + state.correct_answer));
        }
    }

    auto scroll_area = vbox(std::move(body)) |
                       focusPositionRelative(0.0f, state.scroll_y) | vscroll_indicator | yframe | flex;

    auto nav_bar = wrappedtext(nav_hint) | dim;

    return vbox({
               scroll_area,
               separator(),
               nav_bar,
           }) |
           border | size(WIDTH, EQUAL, page_width) | center;
}

inline bool handleEssayQuestionPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state          = ac.essay_question_state;
    const auto &question = state.question;
    auto &correct_count    = state.correct_count;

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
    {
        auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question_idx, state.inputs.size() + 1, state.input.getContent());
        auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));
        const bool is_test_mode = ac.tinfo->mode == TestMode::test;

        if (response.type == ResponseType::correct)
        {
            state.is_last_wrong = false;
            state.inputs.emplace_back(state.input.getContent());
            state.input.clear();
            if (correct_count != question->answers.size())
                ++correct_count;
            return true;
        }

        if (response.type == ResponseType::wrong)
        {
            if (is_test_mode)
            {
                state.inputs.emplace_back(state.input.getContent());
                state.input.clear();
                state.is_last_wrong = true;
                return true;
            }

            auto result = response.payload.get<response::CheckResult *>();
            state.input.clear();
            state.is_last_wrong = true;
            state.correct_answer = result->answer;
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

    return exftxui::handleInputEvent(ac.essay_question_state.input, e);
}

} // namespace mentor::tui
