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

inline ftxui::Elements renderEssayQuestionPanel(AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.essay_question_state;
    auto &correct_count         = state.correct_count;

    std::string stem = std::string{common_question.stem};
    // if (correct_count == question->answers.size())
    // {
    //     for (const auto &line : question->answers)
    //         stem += '\n' + line;
    // }

    Elements body;
    body.push_back(wrappedtext(stem));
    body.push_back(separator());

    ac.place_holder_buffer = "第 " + std::to_string(state.inputs.size() + 1) + " 行";
    state.input.setPlaceholder(ac.place_holder_buffer);

    body.push_back(renderInput(state.input) | border);

    const bool is_test_mode = ac.tinfo.mode == TestMode::test;
    if (!is_test_mode)
    {
        body.push_back(wrappedtext("✗ 回答错误，请重试") | color(Color::Red) | bold);
        body.push_back(wrappedtext("正确答案：" + question_state.correct_answer));
    }

    return body;
}

inline bool handleEssayQuestionPanelEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.essay_question_state;
    auto &correct_count         = state.correct_count;

    if (exftxui::isKeyConfirm(e))
    {
        auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question_idx, state.inputs.size() + 1, state.input.getContent());
        auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));
        const bool is_test_mode = ac.tinfo.mode == TestMode::test;

        if (response.type == ResponseType::correct)
        {
            state.is_last_wrong = false;
            state.inputs.emplace_back(state.input.getContent());
            state.input.clear();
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
            question_state.correct_answer = result->answer;
            return true;
        }
        return true;
    }

    return exftxui::handleInputEvent(ac.essay_question_state.input, e);
}

} // namespace mentor::tui
