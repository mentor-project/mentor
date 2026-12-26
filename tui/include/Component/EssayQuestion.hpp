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

namespace detail
{

inline void applyEssayPracticeRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.essay_question_state;
    auto &correct_count         = state.correct_count;

    std::string stem = std::string{common_question.stem};
    if (state.has_finished)
    {
        for (const auto &line : state.inputs)
        {
            body.push_back(wrappedtext(""));
            body.push_back(wrappedtext(line));
        }
    }
    body.push_back(wrappedtext(stem));

    if (!state.has_finished)
    {
        body.push_back(separator());
        ac.place_holder_buffer = "第 " + std::to_string(state.inputs.size() + 1) + " 行";
        state.input.setPlaceholder(ac.place_holder_buffer);

        body.push_back(renderInput(state.input) | border);
    }

    if (state.is_last_wrong)
    {
        body.push_back(separator());
        body.push_back(wrappedtext("✗ 回答错误，请重试") | color(Color::Red) | bold);
        body.push_back(wrappedtext("正确答案：" + question_state.correct_answer));
    }
}

inline void applyEssayTestRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.essay_question_state;
    auto &correct_count         = state.correct_count;

    std::string stem = std::string{common_question.stem};
    if (state.has_finished)
    {
        for (const auto &line : state.inputs)
        {
            body.push_back(wrappedtext(""));
            body.push_back(wrappedtext(line));
        }
    }
    body.push_back(wrappedtext(stem));

    if (!state.has_finished)
    {
        body.push_back(separator());
        ac.place_holder_buffer = "第 " + std::to_string(state.inputs.size() + 1) + " 行";
        state.input.setPlaceholder(ac.place_holder_buffer);

        body.push_back(renderInput(state.input) | border);
    }
}

inline void applyEssayRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    switch (ac.tinfo.mode)
    {
    case TestMode::practice:
        applyEssayPracticeRenderPolicy(ac, body);
        return;
    case TestMode::test:
        applyEssayTestRenderPolicy(ac, body);
        return;
    default:
        break;
    }
    unreachable("mode unspecified?");
}

inline void applyEssayPracticeEventPolicy(AppContext &ac, Response response)
{
    auto &question_state = ac.question_state;
    auto &state          = ac.essay_question_state;
    auto &correct_count  = state.correct_count;

    if (response.type == ResponseType::correct)
    {
        state.is_last_wrong = false;
        state.inputs.emplace_back(state.input.getContent());
        state.input.clear();
        ++correct_count;
        if (correct_count == state.eeqv.target)
            loadNextQuestion(ac);
        return;
    }

    if (response.type == ResponseType::wrong)
    {
        state.is_last_wrong = true;
        auto result         = response.payload.get<response::CheckResult *>();
        state.input.clear();
        question_state.correct_answer = result->answer;
        return;
    }
    unreachable();
}

inline void applyEssayTestEventPolicy(AppContext &ac, Response response)
{
    auto &question_state = ac.question_state;
    auto &state          = ac.essay_question_state;
    auto &correct_count  = state.correct_count;

    if (response.type == ResponseType::correct)
    {
        state.is_last_wrong = false;
        state.inputs.emplace_back(state.input.getContent());
        state.input.clear();
        ++correct_count;
        if (state.inputs.size() == state.eeqv.target)
            state.has_finished = true;
        return;
    }

    if (response.type == ResponseType::wrong)
    {
        state.inputs.emplace_back(state.input.getContent());
        state.input.clear();
        state.is_last_wrong = true;
        if (state.inputs.size() == state.eeqv.target)
            state.has_finished = true;
        return;
    }
    unreachable();
}

inline void applyEssayEventPolicy(AppContext &ac, Response response)
{
    switch (ac.tinfo.mode)
    {
    case TestMode::practice:
        applyEssayPracticeEventPolicy(ac, std::move(response));
        return;
    case TestMode::test:
        applyEssayTestEventPolicy(ac, std::move(response));
        return;
    default:
        break;
    }
    unreachable("mode unspecified?");
}

} // namespace detail

inline ftxui::Elements renderEssayQuestionPanel(AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.essay_question_state;
    auto &correct_count         = state.correct_count;

    Elements body;
    detail::applyEssayRenderPolicy(ac, body);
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
        detail::applyEssayEventPolicy(ac, std::move(response));
        return true;
    }

    return exftxui::handleInputEvent(ac.essay_question_state.input, e);
}

} // namespace mentor::tui
