#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/PageEnum.hpp"
#include "Page/SelectDirPage.hpp"
#include "Page/SelectFilePage.hpp"
#include <exftxui/Component/ConfirmDialog.hpp>
#include <exftxui/Event/ConfirmDialog.hpp>

namespace mentor::tui
{

inline ftxui::Element renderSelectCurDirPage(AppContext &ac) noexcept
{
    ac.select_cur_dir.setTitle("扫描当前目录下的测试文件？");
    return exftxui::renderConfirmDialog(ac.select_cur_dir) |
           ftxui::size(ftxui::WIDTH, ftxui::LESS_THAN, 60) |
           ftxui::center;
}

inline bool handleSelectCurDirPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (!exftxui::handleConfirmDialogEvent(ac.select_cur_dir, e))
        return false;

    if (ac.select_cur_dir.isConfirmed())
    {
        auto json_filter = [](const std::filesystem::path &p)
        {
            return p.extension() == ".json";
        };
        if (auto files = ac.fs.getCurrentDirFiles(json_filter); files)
        {
            setJsonFileList(ac, std::move(*files));
            ac.pm.navigate(Page::select_file);
        }
        else
        {
            ac.error_info     = "未在当前目录下扫描到测试文件";
            ac.error_on_click = [&ac]()
            {
                ac.pm.back();
            };
            ac.pm.navigate(Page::error);
        }
    }
    else
    {
        auto it = std::filesystem::directory_iterator(ac.cur_path);
        buildListFromIterator(ac, it);
        ac.pm.navigate(Page::select_dir);
    }
    return true;
}

} // namespace mentor::tui
