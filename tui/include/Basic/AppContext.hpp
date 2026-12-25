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

struct ChoiceQuestionState
{
    exftxui::OptionListState panel;
    const ChoiceQuestion *question = nullptr;
    float correctness              = -1.0f;
    float scroll_y                 = 0.0f;
};

struct EssayQuestionState
{
    exftxui::InputState input;
    std::string correct_answer;
    std::vector<std::string> inputs;
    const EssayQuestion *question = nullptr;
    uint32_t correct_count        = 0;
    float scroll_y                = 0.0f;
    bool is_last_wrong            = false;
};

struct AppContext
{
    kernel::Kernel kernel;
    service::FileService fs;
    PageManager pm;
    std::filesystem::path cur_path;
    std::string error_info;
    std::string place_holder_buffer;
    std::vector<std::filesystem::path> files;
    std::vector<std::string> oplist_buffer;
    std::function<void()> error_on_click;
    TestInfo *tinfo{};
    kernel::QuestionHandle cur_question_handle;
    uint32_t cur_question_idx = -1, coming_question_idx{};

    // All interactive state lives here. Components only render it and event
    // handlers only mutate it.
    ChoiceQuestionState choice_question_state;
    EssayQuestionState essay_question_state;
    exftxui::OptionListState list_state;
    exftxui::ConfirmDialogState select_cur_dir;
    exftxui::ConfirmDialogState ensure_select_dir;

    AppContext() : kernel(fs)
    {
        list_state.setMode(exftxui::OptionMode::choice);
        select_cur_dir.setOptions({"是", "否"});
        ensure_select_dir.setOptions({"是", "否"});
    }
};

} // namespace mentor::tui
