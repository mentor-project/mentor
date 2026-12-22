#pragma once

#include "Base/Event/Response.hpp"
#include "Base/Protocol/Model.hpp"
#include "Basic/AppContext.hpp"
#include "Basic/PageEnum.hpp"
#include "Event/LoadTestFile.hpp"
#include "Page/SelectDirPage.hpp"
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Component/OptionList.hpp>
#include <exftxui/Event/OptionList.hpp>
#include <memory>

namespace mentor::tui
{

inline void setJsonFileList(AppContext &ac, std::vector<std::filesystem::path> files)
{
    ac.files = std::move(files);

    ac.oplist_buffer.clear();
    ac.oplist_buffer.reserve(ac.files.size());
    for (const auto &f : ac.files)
        ac.oplist_buffer.emplace_back(f.stem().string());
    ac.list_state.setEntries(ac.oplist_buffer);
}

inline ftxui::Element renderSelectFilePage(const AppContext &ac) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    return vbox({
        wrappedtext("json 文件列表") | bold | center,
        separator(),
        renderOptionList(ac.list_state) | flex,
        separator(),
        wrappedtext("Backspace: 返回上一级    Enter: 确认") | dim,
    });
}

inline void confirmSelectedFile(AppContext &ac)
{
    const int index     = ac.list_state.getCursor();
    if (index < 0 || index >= static_cast<int>(ac.files.size()))
        return;

    auto fid = ac.fs.readJsonFile(ac.files[index]);
    if (fid == -1)
    {
        ac.error_info     = "反序列化json文件失败";
        ac.error_on_click = [&ac]()
        {
            ac.pm.back();
        };
        ac.pm.navigate(Page::error);
        return;
    }

    auto payload  = std::make_unique<event::LoadTestFile>(fid);
    auto response = ac.kernel.handle(toEvent(EventType::load_test_file, payload));
    if (response.type == ResponseType::load_file_failed)
    {
        ac.error_info     = "该json文件不是测试文件";
        ac.error_on_click = [&ac]()
        {
            ac.pm.back();
        };
        ac.pm.navigate(Page::error);
        return;
    }
    ac.tinfo = response.payload.get<TestInfo *>();
    ac.pm.navigate(Page::test_preview);
}

inline bool handleSelectFilePageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (e == ftxui::Event::Backspace)
    {
        buildListFromIterator(ac, tryGetIter(ac.cur_path));
        ac.pm.backTo(Page::select_cur_dir | Page::select_dir);
        return true;
    }

    if (!exftxui::handleOptionListEvent(ac.list_state, e))
        return false;

    if (ac.list_state.isActivated())
        confirmSelectedFile(ac);

    return true;
}

} // namespace mentor::tui
