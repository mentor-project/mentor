#pragma once

#include "Base/Event/Event.hpp"
#include "Base/Event/Response.hpp"
#include "Base/Protocol/Model.hpp"
#include "Basic/AppContext.hpp"
#include "Event/SubmitAnswer.hpp"
#include "Response/CheckResult.hpp"
#include <deque>
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Event/OptionList.hpp>
#include <string>
#include <vector>

namespace mentor::tui
{

inline bool loadChoiceQuestion(AppContext &ac)
{
    if (ac.coming_question == ac.cur_question)
        return true;

    auto *q = ac.kernel.tryGetQuestion<ChoiceQuestion>(ac.coming_question);
    if (!q)
        return false;

    ac.cur_question = ac.coming_question;

    auto &state         = ac.choice_question_state;
    state.question      = q;
    state.correctness   = -1.0f;
    state.panel.clear();
    state.panel.setMode(q->isMultiple() ? exftxui::OptionMode::multiple : exftxui::OptionMode::single);
    state.panel.setEntries(q->options);
    return true;
}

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
    body.push_back(wrappedtext(question->stem) | bold);
    if (!question->hint.empty())
        body.push_back(wrappedtext(question->hint) | dim);
    body.push_back(separator());

    body.push_back(hbox({
        wrappedtext(question->isMultiple() ? "【多选题】" : "【单选题】") | color(Color::Yellow),
        wrappedtext("   分值 " + std::to_string(question->score)) | dim,
    }));

    body.push_back(renderOptionList(state.panel));
    body.push_back(separator());

    if (correctness >= 0.0f)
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
    else
    {
        body.push_back(wrappedtext("↑↓ 移动，Space 勾选，Enter 提交") | dim);
    }

    return vbox(std::move(body)) | border | size(WIDTH, EQUAL, width) | center;
}

inline bool handleChoiceQuestionPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    auto &state          = ac.choice_question_state;
    const auto &question = state.question;
    auto &correctness    = state.correctness;

    assert(question, "question can not be nullptr!");

    if (exftxui::isKeyConfirm(e))
    {
        auto payload  = std::make_unique<event::SubmitAnswer>(ac.cur_question.index, state.panel.checkedMask());
        auto response = ac.kernel.handle(toEvent(EventType::submit_answer, payload));
        if (response.type == ResponseType::correct)
        {
            correctness = 1.0f;
            return true;
        }
        else if (response.type == ResponseType::wrong)
        {
            auto result = response.payload.get<response::CheckResult *>();
            correctness = result->correctness;
            return true;
        }
        return true;
    }

    return exftxui::handleOptionListEvent(state.panel, e);
}

} // namespace mentor::tui
