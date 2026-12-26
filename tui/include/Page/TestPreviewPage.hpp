#pragma once

#include "Base/Event/Response.hpp"
#include "Base/View/View.hpp"
#include "Basic/AppContext.hpp"
#include "Driver/Question.hpp"
#include "Event/RequestQuestion.hpp"
#include "Kernel/Kernel.hpp"
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Helper/KeyBoard.hpp>
#include <memory>

namespace mentor::tui
{

inline std::string_view test_mode_to_string(TestMode mode) noexcept
{
    switch (mode)
    {
    case TestMode::unspecified:
        return "未指定";
    case TestMode::test:
        return "测试";
    case TestMode::practice:
        return "练习";
    }
    assert("unreachale");
    return "";
}

inline ftxui::Element renderTestPreviewPage(const AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    const auto &info = ac.tinfo;

    Elements rows;

    auto add_row = [&rows](std::string_view label, std::string_view value)
    {
        if (value.empty())
            return;
        rows.push_back(hbox({
            wrappedtext(label) | bold | size(WIDTH, EQUAL, 8),
            wrappedtext(value) | flex,
        }));
    };

    add_row("名称", info.name);
    add_row("作者", info.author);

    rows.push_back(hbox({
        wrappedtext("模式") | bold | size(WIDTH, EQUAL, 8),
        wrappedtext(test_mode_to_string(info.mode)) | flex,
    }));

    add_row("ID", std::to_string(info.id));
    add_row("题目数量", std::to_string(info.question_count));
    add_row("分数", std::to_string(info.score));

    if (!std::string_view{info.description}.empty())
    {
        rows.push_back(separator());
        rows.push_back(wrappedtext("描述") | bold);
        rows.push_back(wrappedtext(info.description) | flex);
    }

    return vbox({wrappedtext("测试信息预览") | bold | center,
                 separator(),
                 vbox(std::move(rows)) | flex,
                 separator(),
                 wrappedtext("按回车键继续") | dim}) |
           border | size(WIDTH, LESS_THAN, 60) | center;
}

inline bool handleTestPreviewPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (exftxui::isKeyConfirm(e))
    {
        if (ac.tinfo.mode == TestMode::unspecified)
        {
            ac.oplist_buffer.clear();
            ac.oplist_buffer.push_back("练习");
            ac.oplist_buffer.push_back("测试");
            ac.list_state.setMode(exftxui::OptionMode::choice);
            ac.list_state.setEntries(ac.oplist_buffer);
            ac.pm.navigate(Page::select_mode);
            return true;
        }
        loadQuestion(ac);
        return true;
    }
    return false;
}

} // namespace mentor::tui
