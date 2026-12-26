#pragma once

#include "Basic/PageManager.hpp"
#include "Kernel/Kernel.hpp"
#include "Service/FileService.hpp"
#include <exftxui/State/ConfirmDialog.hpp>
#include <exftxui/State/Input.hpp>
#include <exftxui/State/OptionList.hpp>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace mentor::tui
{

struct BaseQuestionState
{
    std::string correct_answer;
    CommonQuestionView cqv;
    float scroll_y = 0.0f;

    void clear() noexcept
    {
        correct_answer.clear();
        cqv.clear();
        scroll_y = 0.0f;
    }

    bool empty() const noexcept
    {
        return cqv.empty();
    }
};

struct ChoiceQuestionState
{
    exftxui::OptionListState panel;
    ChoiceExtraQuestionView ceqv;
    uint32_t selection = 0u;
    float correctness  = -1.0f;

    void clear()
    {
        panel.clear();
        ceqv.clear();
        selection   = 0u;
        correctness = -1.0f;
    }

    bool empty() const noexcept
    {
        return ceqv.empty();
    }
};

struct EssayQuestionState
{
    exftxui::InputState input;
    std::vector<std::string> inputs;
    EssayExtraQuestionView eeqv;
    uint32_t correct_count = 0u;
    bool is_last_wrong     = false;
    bool has_finished      = false;

    void clear()
    {
        input.clear();
        inputs.clear();
        eeqv.clear();
        correct_count = 0u;
        is_last_wrong = false;
        has_finished  = false;
    }

    bool empty() const noexcept
    {
        return eeqv.empty();
    }
};

struct AppContext
{
    kernel::Kernel kernel;
    EssayQuestionState essay_question_state;
    service::FileService fs;
    ChoiceQuestionState choice_question_state;
    PageManager pm;
    exftxui::ConfirmDialogState select_cur_dir;
    exftxui::ConfirmDialogState ensure_select_dir;
    BaseQuestionState question_state;
    exftxui::OptionListState list_state;
    std::filesystem::path cur_path;
    TestInfoView tinfo;
    std::string error_info;
    std::string place_holder_buffer;
    std::function<void()> error_on_click;
    std::vector<std::filesystem::path> files;
    std::vector<std::string> oplist_buffer;
    kernel::QuestionHandle cur_question_handle;
    uint32_t cur_question_idx = -1, coming_question_idx{};

    AppContext() : kernel(fs)
    {
        list_state.setMode(exftxui::OptionMode::choice);
        select_cur_dir.setOptions({"是", "否"});
        ensure_select_dir.setOptions({"是", "否"});
    }
};

} // namespace mentor::tui
