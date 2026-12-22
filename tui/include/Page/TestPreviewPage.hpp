#pragma once

#include "Base/Event/Response.hpp"
#include "Base/Protocol/Model.hpp"
#include "Basic/AppContext.hpp"
#include "Event/RequestQuestion.hpp"
#include "Kernel/Kernel.hpp"
#include "Page/ChoiceQuestionPage.hpp"
#include <exftxui/Element/WrappedText.hpp>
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

    if (!ac.tinfo)
        return wrappedtext("没有测试信息");

    const auto &info = *ac.tinfo;

    Elements rows;

    auto add_row = [&rows](const std::string &label, const std::string &value)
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

    if (!info.description.empty())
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
        auto payload  = std::make_unique<event::RequestQuestion>(ac.cur_question.index);
        auto response = ac.kernel.handle(toEvent(EventType::request_question, payload));
        if (response.type == ResponseType::post_question_failed)
        {
            ac.error_info     = "加载问题失败";
            ac.error_on_click = [&ac]()
            {
                ac.pm.back();
            };
            ac.pm.navigate(Page::error);
            return true;
        }
        ac.coming_question = *response.payload.get<kernel::QuestionHandle *>();
        if (ac.kernel.is<ChoiceQuestion>(ac.coming_question))
        {
            if (!loadChoiceQuestion(ac))
            {
                ac.error_info     = "加载问题失败";
                ac.error_on_click = [&ac]()
                {
                    ac.pm.back();
                };
                ac.pm.navigate(Page::error);
                return true;
            }
            ac.pm.navigate(Page::choice_question);
        }
        else
        {
            ac.pm.navigate(Page::essay_question);
        }
        return true;
    }
    return false;
}

} // namespace mentor::tui
