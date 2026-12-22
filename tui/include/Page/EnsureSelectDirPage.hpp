#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/PageEnum.hpp"
#include "Page/SelectFilePage.hpp"
#include <exftxui/Component/ConfirmDialog.hpp>
#include <exftxui/Event/ConfirmDialog.hpp>

namespace mentor::tui
{

inline ftxui::Element renderEnsureSelectDirPage(AppContext &ac) noexcept
{
    ac.ensure_select_dir.setTitle("确定选择当前目录");
    return exftxui::renderConfirmDialog(ac.ensure_select_dir) |
           ftxui::size(ftxui::WIDTH, ftxui::LESS_THAN, 60) |
           ftxui::center;
}

inline bool handleEnsureSelectDirPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (!exftxui::handleConfirmDialogEvent(ac.ensure_select_dir, e))
        return false;

    if (ac.ensure_select_dir.isConfirmed())
    {
        auto json_filter = [](const std::filesystem::path &p)
        {
            return p.extension() == ".json";
        };
        if (auto files = ac.fs.getDirFiles(ac.cur_path, json_filter); files)
        {
            setJsonFileList(ac, std::move(*files));
            ac.pm.navigate(Page::select_file);
        }
        else
        {
            ac.error_info     = "未在当前目录下扫描到测试文件";
            ac.error_on_click = [&ac]()
            {
                ac.pm.backTo(Page::select_dir);
            };
            ac.pm.navigate(Page::error);
        }
    }
    else
    {
        ac.pm.back();
    }
    return true;
}

} // namespace mentor::tui
