#pragma once

#include "Basic/AppContext.hpp"
#include "Basic/PageEnum.hpp"
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Event/OptionList.hpp>
#include <filesystem>

namespace mentor::tui
{

inline std::filesystem::directory_iterator tryGetIter(const std::filesystem::path &p) noexcept
{
    std::error_code ec;
    auto it = std::filesystem::directory_iterator(p, ec);

    if (ec)
        return {};

    return it;
}

inline void buildListFromIterator(AppContext &ac, const std::filesystem::directory_iterator &it) noexcept
{
    ac.files.clear();
    for (const auto &entry : it)
    {
        auto p = static_cast<std::filesystem::path>(entry);
        ac.files.emplace_back(p);
    }

    auto cmp = [](const std::filesystem::path &a, const std::filesystem::path &b)
    {
        if (!std::filesystem::is_directory(a) || !std::filesystem::is_directory(b))
            return std::filesystem::is_directory(a);
        return a < b;
    };
    std::sort(ac.files.begin(), ac.files.end(), cmp);

    ac.oplist_buffer.clear();
    ac.oplist_buffer.reserve(ac.files.size());
    for (const auto &p : ac.files)
    {
        if (std::filesystem::is_directory(p))
            ac.oplist_buffer.emplace_back(p.filename().string() + "/");
        else
            ac.oplist_buffer.emplace_back(p.filename().string());
    }
    ac.list_state.setEntries(ac.oplist_buffer);
}

inline ftxui::Element renderSelectDirPage(const AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    return vbox({
        wrappedtext("目录视图") | bold | center,
        separator(),
        renderOptionList(ac.list_state) | flex,
        separator(),
        wrappedtext("Backspace: 返回上一级    E: 选择当前目录") | dim,
    });
}

inline void enterSelectedDir(AppContext &ac)
{
    const int index = ac.list_state.getCursor();
    if (index < 0 || index >= ac.files.size())
        return;

    // Copy the target before rebuilding the list, which clears ac.files.
    const auto target = ac.files[index];
    if (!std::filesystem::is_directory(target))
    {
        ac.error_info     = "请不要进入文件";
        ac.error_on_click = [&ac]()
        {
            ac.pm.back();
        };
        ac.pm.navigate(Page::error);
        return;
    }

    auto it = tryGetIter(target);
    if (it == std::filesystem::directory_iterator{})
    {
        ac.error_info     = "权限不足，无法访问该文件夹";
        ac.error_on_click = [&ac]()
        {
            ac.pm.back();
        };
        ac.pm.navigate(Page::error);
        return;
    }

    ac.cur_path = target;
    buildListFromIterator(ac, it);
}

inline bool handleSelectDirPageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (e == ftxui::Event::Backspace)
    {
        auto parent = ac.cur_path.parent_path();
        if (parent.empty())
            return true;

        ac.cur_path = std::move(parent);
        buildListFromIterator(ac, tryGetIter(ac.cur_path));
        return true;
    }

    if (e == ftxui::Event::E || e == ftxui::Event::e)
    {
        ac.pm.navigate(Page::ensure_select_dir);
        return true;
    }

    if (exftxui::isKeyConfirm(e))
    {
        enterSelectedDir(ac);
        return true;
    }

    return exftxui::handleOptionListEvent(ac.list_state, e);
}

} // namespace mentor::tui
