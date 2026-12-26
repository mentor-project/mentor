#pragma once

#include "Base/Event/Response.hpp"
#include "Base/View/View.hpp"
#include "Basic/AppContext.hpp"
#include "Driver/Question.hpp"
#include "Event/RequestQuestion.hpp"
#include "Kernel/Kernel.hpp"
#include "exftxui/Event/OptionList.hpp"
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Helper/KeyBoard.hpp>
#include <memory>

namespace mentor::tui
{

inline ftxui::Element renderSelectModePage(AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    return vbox({
        wrappedtext("选择模式") | bold | center,
        renderOptionList(ac.list_state) | flex,
        separator(),
        wrappedtext("Enter 确认") | dim,
    });
}

inline bool handleSelectModePageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (!exftxui::handleOptionListEvent(ac.list_state, e))
        return false;

    if (ac.list_state.isActivated()){
        ac.tinfo.mode = ac.list_state.getCursor() == 0 ? TestMode::practice : TestMode::test;
        loadQuestion(ac);
        return true;
    }

    return false;
}

} // namespace mentor::tui
