#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/PageEnum.hpp"
#include "Page/ChoiceQuestionPage.hpp"
#include "Page/EnsureSelectDirPage.hpp"
#include "Page/ErrorPage.hpp"
#include "Page/EssayQuestionPage.hpp"
#include "Page/SelectCurDirPage.hpp"
#include "Page/SelectDirPage.hpp"
#include "Page/SelectFilePage.hpp"
#include "Page/TestPreviewPage.hpp"
#include "Page/WelcomePage.hpp"
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

namespace mentor::tui
{

class AppRoot : public ftxui::ComponentBase
{
public:
    explicit AppRoot(AppContext &ac) : m_ac(ac)
    {
        m_ac.cur_path = "C:/";
    }

    ftxui::Element OnRender() override
    {
        switch (m_ac.pm.getCurrentPage())
        {
        case Page::welcome:
            return renderWelcomePage(m_ac);
        case Page::select_cur_dir:
            return renderSelectCurDirPage(m_ac);
        case Page::select_dir:
            return renderSelectDirPage(m_ac);
        case Page::ensure_select_dir:
            return renderEnsureSelectDirPage(m_ac);
        case Page::select_file:
            return renderSelectFilePage(m_ac);
        case Page::test_preview:
            return renderTestPreviewPage(m_ac);
        case Page::choice_question:
            return renderChoiceQuestionPage(m_ac);
        case Page::essay_question:
            return renderEssayQuestionPage(m_ac);
        case Page::error:
            return renderErrorPage(m_ac);
        default:
            return ftxui::text("");
        }
    }

    bool OnEvent(ftxui::Event e) override
    {
        switch (m_ac.pm.getCurrentPage())
        {
        case Page::welcome:
            return handleWelcomePageEvent(m_ac, e);
        case Page::select_cur_dir:
            return handleSelectCurDirPageEvent(m_ac, e);
        case Page::select_dir:
            return handleSelectDirPageEvent(m_ac, e);
        case Page::ensure_select_dir:
            return handleEnsureSelectDirPageEvent(m_ac, e);
        case Page::select_file:
            return handleSelectFilePageEvent(m_ac, e);
        case Page::test_preview:
            return handleTestPreviewPageEvent(m_ac, e);
        case Page::choice_question:
            return handleChoiceQuestionPageEvent(m_ac, e);
        case Page::essay_question:
            return handleEssayQuestionPageEvent(m_ac, e);
        case Page::error:
            return handleErrorPageEvent(m_ac, e);
        default:
            return false;
        }
    }

private:
    AppContext &m_ac;
};

} // namespace mentor::tui
