#pragma once

#include "Base/Event/Event.hpp"
#include "Base/Event/Response.hpp"
#include "Basic/AppContext.hpp"
#include "Driver/Question.hpp"
#include "Event/SubmitAnswer.hpp"
#include "Response/CheckResult.hpp"
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Event/OptionList.hpp>

namespace mentor::tui
{

namespace detail
{

inline void applyChoicePracticeRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.choice_question_state;
    auto &correctness           = state.correctness;

    if (correctness >= 0.0f && correctness != 1.0f)
    {
        body.push_back(wrappedtext("✗ 回答错误") | color(Color::Red) | bold);
        body.push_back(wrappedtext("正确答案：" + question_state.correct_answer));
        if (!common_question.solution.empty())
        {
            body.push_back(separator());
            body.push_back(wrappedtext("解析") | bold);
            body.push_back(wrappedtext(common_question.solution) | dim);
        }
    }
}

inline void applyChoiceTestRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    // No Policy
}

inline void applyChoiceRenderPolicy(AppContext &ac, ftxui::Elements &body)
{
    switch (ac.tinfo.mode)
    {
    case TestMode::practice:
        applyChoicePracticeRenderPolicy(ac, body);
        return;
    case TestMode::test:
        applyChoiceTestRenderPolicy(ac, body);
        return;
    default:
        break;
    }
    unreachable("mode unspecified?");
}

inline void applyChoicePracticeEventPolicy(AppContext &ac)
{
    auto &state       = ac.choice_question_state;
    auto &correctness = state.correctness;

    auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question_idx, state.panel.checkedMask());
    auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));

    if (response.type == ResponseType::correct)
    {
        correctness = 1.0f;
        loadNextQuestion(ac);
        return;
    }
    if (response.type == ResponseType::wrong)
    {
        auto result = response.payload.get<response::CheckResult *>();
        correctness = result->correctness;
        return;
    }
    unreachable();
}

inline void applyChoiceTestEventPolicy(AppContext &ac)
{
    auto &state       = ac.choice_question_state;
    auto &correctness = state.correctness;

    auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question_idx, state.panel.checkedMask());
    auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));

    if (response.type == ResponseType::correct)
    {
        correctness = 1.0f;
        return;
    }
    if (response.type == ResponseType::wrong)
    {
        auto result = response.payload.get<response::CheckResult *>();
        correctness = result->correctness;
        return;
    }
    unreachable();
}

inline void applyChoiceEventPolicy(AppContext &ac)
{
    switch (ac.tinfo.mode)
    {
    case TestMode::practice:
        applyChoicePracticeEventPolicy(ac);
        return;
    case TestMode::test:
        applyChoiceTestEventPolicy(ac);
        return;
    default:
        break;
    }
    unreachable("mode unspecified?");
}

} // namespace detail

inline ftxui::Elements renderChoiceQuestionPanel(AppContext &ac)
{
    using namespace ftxui;
    using namespace exftxui;

    auto &question_state        = ac.question_state;
    const auto &common_question = question_state.cqv;
    auto &state                 = ac.choice_question_state;
    const auto &ext             = state.ceqv;
    auto &correctness           = state.correctness;

    Elements body;
    body.push_back(wrappedtext(common_question.stem) | bold);
    body.push_back(separator());

    body.push_back(wrappedtext(ext.is_multiple ? "【多选题】" : "【单选题】") | color(Color::Yellow));
    body.push_back(renderOptionList(state.panel));
    if (!std::string_view{common_question.hint}.empty())
        body.push_back(wrappedtext(common_question.hint) | dim);
    body.push_back(separator());

    detail::applyChoiceRenderPolicy(ac, body);

    return body;
}

inline bool handleChoiceQuestionPanelEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state       = ac.choice_question_state;
    auto &correctness = state.correctness;

    if (exftxui::isKeyConfirm(e))
    {
        detail::applyChoiceEventPolicy(ac);
        return true;
    }

    return exftxui::handleOptionListEvent(state.panel, e);
}

} // namespace mentor::tui
