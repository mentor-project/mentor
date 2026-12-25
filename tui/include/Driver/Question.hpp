#pragma once

#include "Base/Event/Response.hpp"
#include "Basic/AppContext.hpp"
#include "Event/RequestQuestion.hpp"

namespace mentor::tui
{

namespace detail
{

inline bool loadChoiceQuestion(AppContext &ac)
{
    if (ac.coming_question_idx == ac.cur_question_idx)
        return true;

    auto *q = ac.kernel.tryGetQuestion<ChoiceQuestion>(ac.cur_question_handle);
    if (!q)
        return false;

    ac.cur_question_idx = ac.coming_question_idx;
    // We do not modify coming_question_idx here, it should be modified by handleEvent.

    auto &state       = ac.choice_question_state;
    state.question    = q;
    state.correctness = -1.0f;
    state.panel.clear();
    state.panel.setMode(q->isMultiple() ? exftxui::OptionMode::multiple : exftxui::OptionMode::single);
    state.panel.setEntries(q->options);
    return true;
}

inline bool loadEssayQuestion(AppContext &ac)
{
    if (ac.coming_question_idx == ac.cur_question_idx)
        return true;

    auto *q = ac.kernel.tryGetQuestion<EssayQuestion>(ac.cur_question_handle);
    if (!q)
        return false;

    ac.cur_question_idx = ac.coming_question_idx;
    // We do not modify coming_question_idx here, it should be modified by handleEvent.

    auto &state          = ac.essay_question_state;
    state.question       = q;
    state.correct_answer.clear();
    state.correct_count  = 0;
    state.inputs.clear();
    state.input.clear();
    state.scroll_y = 0.0f;
    return true;
}

} // namespace detail

inline void loadQuestion(AppContext &ac)
{
    auto payload  = std::make_unique<event::RequestQuestion>(ac.coming_question_idx);
    auto response = ac.kernel.handle(toEvent(EventType::request_question, payload));
    if (response.type == ResponseType::post_question_failed)
    {
        ac.error_info     = "加载问题失败 - post_question_failed";
        ac.error_on_click = [&ac]()
        {
            ac.pm.back();
        };
        ac.pm.navigate(Page::error);
        return;
    }
    ac.cur_question_handle = *response.payload.get<kernel::QuestionHandle *>();
    if (ac.kernel.is<ChoiceQuestion>(ac.cur_question_handle))
    {
        if (!detail::loadChoiceQuestion(ac))
        {
            ac.error_info     = "加载问题失败 - load_choice_question";
            ac.error_on_click = [&ac]()
            {
                ac.pm.back();
            };
            ac.pm.navigate(Page::error);
        }
        ac.pm.navigate(Page::choice_question);
        return;
    }
    else
    {
        if (!detail::loadEssayQuestion(ac))
        {
            ac.error_info     = "加载问题失败 - load_essay_question";
            ac.error_on_click = [&ac]()
            {
                ac.pm.back();
            };
            ac.pm.navigate(Page::error);
        }
        ac.pm.navigate(Page::essay_question);
        return;
    }
}

inline void loadPrevQuestion(AppContext &ac)
{
    if (ac.cur_question_idx > 0)
        ac.coming_question_idx = ac.cur_question_idx - 1;

    loadQuestion(ac);
}

inline void loadNextQuestion(AppContext &ac)
{
    if (ac.cur_question_idx < ac.tinfo->question_count - 1)
        ac.coming_question_idx = ac.cur_question_idx + 1;

    loadQuestion(ac);
}

inline void loadJumpQuestion(AppContext &ac, uint32_t target)
{
    if (target > 0 && target < ac.tinfo->question_count - 1)
        ac.coming_question_idx = target;

    loadQuestion(ac);
}

} // namespace mentor::tui
