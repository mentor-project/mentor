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

    auto view = ac.kernel.tryGetQuestionView<ChoiceQuestionView>(ac.cur_question_handle);
    if (view->first.empty() && view->second.empty())
        return false;

    ac.cur_question_idx = ac.coming_question_idx;
    // We do not modify coming_question_idx here, it should be modified by handleEvent.

    auto &question_state = ac.question_state;
    question_state.clear();
    question_state.cqv = view->first;
    auto &state        = ac.choice_question_state;
    state.clear();
    state.ceqv        = view->second;
    state.correctness = -1.0f;
    state.panel.setMode(state.ceqv.is_multiple ? exftxui::OptionMode::multiple : exftxui::OptionMode::single);
    state.panel.setEntries(state.ceqv.options);
    return true;
}

inline bool loadEssayQuestion(AppContext &ac)
{
    if (ac.coming_question_idx == ac.cur_question_idx)
        return true;

    auto view = ac.kernel.tryGetQuestionView<EssayQuestionView>(ac.cur_question_handle);
    if (view->first.empty() && view->second.empty())
        return false;

    ac.cur_question_idx = ac.coming_question_idx;
    // We do not modify coming_question_idx here, it should be modified by handleEvent.

    auto &question_state = ac.question_state;
    question_state.clear();
    question_state.cqv = view->first;
    auto &state        = ac.essay_question_state;
    state.clear();
    state.eeqv = view->second;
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
    if (ac.kernel.is<ChoiceQuestionView>(ac.cur_question_handle))
    {
        if (!detail::loadChoiceQuestion(ac))
        {
            ac.error_info     = "加载问题失败 - load_choice_question";
            ac.error_on_click = [&ac]()
            {
                ac.pm.back();
            };
            ac.pm.navigate(Page::error);
            return;
        }
        ac.pm.navigate(Page::question);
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
            return;
        }
        ac.pm.navigate(Page::question);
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
    if (ac.cur_question_idx < ac.tinfo.question_count - 1)
        ac.coming_question_idx = ac.cur_question_idx + 1;

    loadQuestion(ac);
}

inline void loadJumpQuestion(AppContext &ac, uint32_t target)
{
    if (target > 0 && target < ac.tinfo.question_count - 1)
        ac.coming_question_idx = target;

    loadQuestion(ac);
}

} // namespace mentor::tui
