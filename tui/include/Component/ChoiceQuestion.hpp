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

    const bool is_test_mode = ac.tinfo.mode == TestMode::test;
    if (!is_test_mode && correctness >= 0.0f)
    {
        body.push_back(correctness == 1.0f
                           ? wrappedtext("✓ 回答正确") | color(Color::Green) | bold
                           : wrappedtext("✗ 回答错误") | color(Color::Red) | bold);
        if (correctness != 1.0f)
            body.push_back(wrappedtext("正确答案：" + question_state.correct_answer));
        if (!std::string_view{common_question.solution}.empty())
        {
            body.push_back(separator());
            body.push_back(wrappedtext("解析") | bold);
            body.push_back(wrappedtext(common_question.solution) | dim);
        }
    }

    return body;
}

inline bool handleChoiceQuestionPanelEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state       = ac.choice_question_state;
    auto &correctness = state.correctness;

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

    return exftxui::handleOptionListEvent(state.panel, e);
}

} // namespace mentor::tui
