#pragma once

namespace mentor::tui
{

inline constexpr int page_width               = 72;
inline constexpr float scroll_step            = 0.05f;
inline constexpr int question_panel_min_width = 72;

inline constexpr const char *nav_hint_practice = "使用滚轮滚动 Enter 提交";
inline constexpr const char *nav_hint_test = "使用滚轮滚动 F2 上一题 F3 下一题 Enter 提交";

} // namespace mentor::tui
