#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <ftxui/dom/node.hpp>
#include <ftxui/dom/requirement.hpp>
#include <ftxui/dom/selection.hpp>
#include <ftxui/screen/box.hpp>
#include <ftxui/screen/screen.hpp>
#include <ftxui/screen/string.hpp>

namespace mentor::tui
{

// A text element that wraps its content to the width of the box assigned to
// it. Unlike ftxui::text(), which splits lines only on '\n', this element
// handles CJK text (fullwidth characters) as well as mixed CJK/Latin text:
//   - CJK characters can be broken between any two characters;
//   - Latin words are kept together and break at spaces (or are hard-split
//     when a single word is wider than the box);
//   - closing punctuation does not start a line and opening punctuation does
//     not end a line;
//   - spaces at a soft line break are dropped.
class LongText : public ftxui::Node
{
public:
    explicit LongText(std::string_view text) : m_glyphs(ftxui::Utf8ToGlyphs(text))
    {
        int current_width = 0;
        m_natural_width   = 0;
        for (const auto &glyph : m_glyphs)
        {
            if (glyph == "\n")
            {
                m_natural_width = std::max(m_natural_width, current_width);
                current_width   = 0;
                continue;
            }
            ++current_width;
        }
        m_natural_width = std::max(m_natural_width, current_width);
        m_asked_width   = std::max(m_natural_width, 1);
        buildTokens();
    }

    void Check(ftxui::Node::Status *status) override
    {
        if (status->iteration == 0)
            m_need_iteration = true;
        status->need_iteration |= m_need_iteration;
    }

    void ComputeRequirement() override
    {
        selection_rows_.clear();
        ensureWrapped(m_asked_width);

        requirement_               = ftxui::Requirement{};
        requirement_.min_x         = m_natural_width;
        requirement_.min_y         = static_cast<int>(m_lines.size());
        requirement_.flex_shrink_x = 1;
        m_required_lines           = requirement_.min_y;
    }

    void SetBox(ftxui::Box box) override
    {
        box_            = box;
        m_asked_width   = std::max(1, box.x_max - box.x_min + 1);
        ensureWrapped(m_asked_width);
        m_need_iteration = static_cast<int>(m_lines.size()) != m_required_lines;
    }

    void Select(ftxui::Selection &selection) override
    {
        const ftxui::Box selection_box = ftxui::Box::Intersection(selection.GetBox(), box_);
        if (selection_box.IsEmpty())
            return;

        const std::size_t lines_count = m_lines.size();
        const std::size_t first       = static_cast<std::size_t>(selection_box.y_min - box_.y_min);
        const std::size_t last        = std::min<std::size_t>(
            static_cast<std::size_t>(selection_box.y_max - box_.y_min + 1), lines_count);
        if (first >= last)
            return;

        selection_first_line_ = first;
        selection_rows_.assign(last - first, {-1, -1});

        for (std::size_t i = first; i < last; ++i)
        {
            const int y                     = box_.y_min + static_cast<int>(i);
            const ftxui::Box row_box{box_.x_min, box_.x_max, y, y};
            const ftxui::Selection row_sel  = selection.SaturateHorizontal(row_box);
            const int sel_start             = row_sel.GetBox().x_min;
            const int sel_end               = row_sel.GetBox().x_max;
            selection_rows_[i - first]      = {sel_start, sel_end};

            std::string part;
            int x            = box_.x_min;
            const auto &line = m_lines[i];
            for (std::size_t j = line.begin; j < line.end; ++j, ++x)
            {
                if (sel_start <= x && x <= sel_end)
                    part += m_glyphs[j];
            }
            selection.AddPart(std::move(part), y, sel_start, sel_end);
        }
    }

    void Render(ftxui::Screen &screen) override
    {
        const auto visible_box = ftxui::Box::Intersection(screen.stencil, box_);
        if (visible_box.IsEmpty())
            return;

        int y                     = visible_box.y_min;
        const std::size_t first   = static_cast<std::size_t>(visible_box.y_min - box_.y_min);
        const std::size_t last    = std::min<std::size_t>(
            static_cast<std::size_t>(visible_box.y_max - box_.y_min + 1), m_lines.size());

        for (std::size_t line = first; line < last; ++line, ++y)
        {
            const auto &range = m_lines[line];
            int x             = box_.x_min;
            for (std::size_t j = range.begin; j < range.end && x <= box_.x_max; ++j, ++x)
            {
                auto &cell     = screen.CellAt(x, y);
                cell.character = m_glyphs[j];

                const std::size_t sel_index = line - selection_first_line_;
                if (sel_index < selection_rows_.size())
                {
                    const auto &[sel_start, sel_end] = selection_rows_[sel_index];
                    if (sel_start != -1 && x >= sel_start && x <= sel_end)
                        screen.GetSelectionStyle()(cell);
                }
            }
        }
    }

private:
    enum class ClusterKind
    {
        newline,
        space,
        word,
        wide,
        open,
        close
    };

    struct Cluster
    {
        std::size_t begin;
        std::size_t end;
        int width;
        ClusterKind kind;
    };

    enum class TokenKind
    {
        text,
        space,
        newline,
        open,
        close
    };

    struct Token
    {
        std::size_t begin;
        std::size_t end;
        int width;
        TokenKind kind;
    };

    struct Line
    {
        std::size_t begin;
        std::size_t end;
    };

    static bool isOpeningPunct(std::string_view glyph) noexcept
    {
        static constexpr std::string_view kPuncts[] = {
            "（", "【", "《", "「", "『", "〈", "〔", "［", "｛",
            "“", "‘", "(", "[", "{",
        };
        for (const auto punct : kPuncts)
        {
            if (glyph == punct)
                return true;
        }
        return false;
    }

    static bool isClosingPunct(std::string_view glyph) noexcept
    {
        static constexpr std::string_view kPuncts[] = {
            "，", "。", "、", "；", "：", "？", "！", "）", "】", "》",
            "」", "』", "〉", "〕", "］", "｝", "”", "’",
            ")", "]", "}", ",", ";", ":", "!", "?",
        };
        for (const auto punct : kPuncts)
        {
            if (glyph == punct)
                return true;
        }
        return false;
    }

    // Split the glyphs into clusters and merge them into breakable tokens.
    // ftxui::Utf8ToGlyphs() emits one entry per cell, so a fullwidth character
    // becomes two entries (the character and an empty continuation). Clusters
    // keep those two entries together, while tokens group clusters that must
    // stay on the same line (a Latin word, a character with its trailing
    // punctuation, an opening punctuation with the following character, ...).
    void buildTokens() noexcept
    {
        std::vector<Cluster> clusters;
        clusters.reserve(m_glyphs.size());
        for (std::size_t i = 0; i < m_glyphs.size();)
        {
            const std::string &glyph = m_glyphs[i];
            if (glyph == "\n")
            {
                clusters.push_back({i, i + 1, 1, ClusterKind::newline});
                ++i;
                continue;
            }

            const bool fullwidth   = i + 1 < m_glyphs.size() && m_glyphs[i + 1].empty();
            const std::size_t end  = fullwidth ? i + 2 : i + 1;
            const int width        = static_cast<int>(end - i);

            ClusterKind kind;
            if (glyph == " " || glyph == "\u3000")
                kind = ClusterKind::space;
            else if (isOpeningPunct(glyph))
                kind = ClusterKind::open;
            else if (isClosingPunct(glyph))
                kind = ClusterKind::close;
            else if (fullwidth)
                kind = ClusterKind::wide;
            else
                kind = ClusterKind::word;

            clusters.push_back({i, end, width, kind});
            i = end;
        }

        std::vector<Token> raw;
        raw.reserve(clusters.size());
        for (std::size_t i = 0; i < clusters.size();)
        {
            const Cluster &cluster = clusters[i];
            switch (cluster.kind)
            {
            case ClusterKind::newline:
                raw.push_back({cluster.begin, cluster.end, cluster.width, TokenKind::newline});
                ++i;
                break;
            case ClusterKind::space:
            {
                Token token{cluster.begin, cluster.end, cluster.width, TokenKind::space};
                ++i;
                while (i < clusters.size() && clusters[i].kind == ClusterKind::space)
                {
                    token.end = clusters[i].end;
                    token.width += clusters[i].width;
                    ++i;
                }
                raw.push_back(token);
                break;
            }
            case ClusterKind::word:
            {
                Token token{cluster.begin, cluster.end, cluster.width, TokenKind::text};
                ++i;
                while (i < clusters.size() && clusters[i].kind == ClusterKind::word)
                {
                    token.end = clusters[i].end;
                    token.width += clusters[i].width;
                    ++i;
                }
                raw.push_back(token);
                break;
            }
            case ClusterKind::wide:
                raw.push_back({cluster.begin, cluster.end, cluster.width, TokenKind::text});
                ++i;
                break;
            case ClusterKind::open:
                raw.push_back({cluster.begin, cluster.end, cluster.width, TokenKind::open});
                ++i;
                break;
            case ClusterKind::close:
                raw.push_back({cluster.begin, cluster.end, cluster.width, TokenKind::close});
                ++i;
                break;
            }
        }

        // Glue closing punctuation to the preceding token so it never starts
        // a line.
        std::vector<Token> merged;
        merged.reserve(raw.size());
        for (const Token &token : raw)
        {
            if (token.kind == TokenKind::close && !merged.empty() &&
                (merged.back().kind == TokenKind::text || merged.back().kind == TokenKind::close))
            {
                merged.back().end = token.end;
                merged.back().width += token.width;
                continue;
            }
            merged.push_back(token);
        }

        // Glue opening punctuation to the following token so it never ends a
        // line.
        m_tokens.clear();
        m_tokens.reserve(merged.size());
        for (std::size_t i = merged.size(); i-- > 0;)
        {
            Token token = merged[i];
            if (token.kind == TokenKind::open)
            {
                if (!m_tokens.empty() && m_tokens.back().kind == TokenKind::text)
                {
                    m_tokens.back().begin = token.begin;
                    m_tokens.back().width += token.width;
                    continue;
                }
                token.kind = TokenKind::text;
                m_tokens.push_back(token);
                continue;
            }
            if (token.kind == TokenKind::close)
                token.kind = TokenKind::text;
            m_tokens.push_back(token);
        }
        std::reverse(m_tokens.begin(), m_tokens.end());
    }

    void ensureWrapped(int width)
    {
        if (width < 1)
            width = 1;
        if (m_wrapped_width == width)
            return;
        m_lines         = wrap(width);
        m_wrapped_width = width;
    }

    std::vector<Line> wrap(int max_width) const
    {
        // Hard-split tokens that are wider than a whole line (long Latin
        // words, long phrases glued together, ...).
        std::vector<Token> tokens;
        tokens.reserve(m_tokens.size());
        for (const Token &token : m_tokens)
        {
            if (token.kind != TokenKind::text || token.width <= max_width)
            {
                tokens.push_back(token);
                continue;
            }
            std::size_t pos = token.begin;
            while (pos < token.end)
            {
                const std::size_t chunk_begin = pos;
                int width                     = 0;
                while (pos < token.end)
                {
                    const bool fullwidth = pos + 1 < token.end && m_glyphs[pos + 1].empty();
                    const std::size_t next = fullwidth ? pos + 2 : pos + 1;
                    const int cluster_width = static_cast<int>(next - pos);
                    if (width > 0 && width + cluster_width > max_width)
                        break;
                    width += cluster_width;
                    pos = next;
                }
                tokens.push_back({chunk_begin, pos, width, TokenKind::text});
            }
        }

        std::vector<Line> lines;
        lines.reserve(4);

        std::size_t line_anchor   = 0;
        std::size_t line_begin    = 0;
        std::size_t line_trim_end = 0;
        int line_width            = 0;
        bool line_started         = false;
        bool wrapped_line         = false;
        bool after_newline        = true;

        auto reset_line = [&](std::size_t anchor, bool wrapped)
        {
            line_anchor   = anchor;
            line_begin    = anchor;
            line_trim_end = anchor;
            line_width    = 0;
            line_started  = false;
            wrapped_line  = wrapped;
        };
        auto emit_line = [&]()
        {
            if (line_started)
                lines.push_back({line_begin, line_trim_end});
            else
                lines.push_back({line_anchor, line_anchor});
        };
        // Trailing spaces at a soft wrap are dropped together with the space
        // that triggered it; a line made only of spaces is not worth keeping.
        auto emit_wrapped_line = [&]()
        {
            if (line_started && line_trim_end > line_begin)
                lines.push_back({line_begin, line_trim_end});
        };

        reset_line(0, false);
        for (const Token &token : tokens)
        {
            if (token.kind == TokenKind::newline)
            {
                emit_line();
                reset_line(token.end, false);
                after_newline = true;
                continue;
            }

            if (token.kind == TokenKind::space)
            {
                if (!line_started && wrapped_line)
                    continue;
                if (line_width + token.width > max_width)
                {
                    if (line_started)
                    {
                        emit_wrapped_line();
                        reset_line(token.end, true);
                        after_newline = false;
                    }
                    continue;
                }
                if (!line_started)
                {
                    line_started  = true;
                    line_begin    = token.begin;
                    line_trim_end = token.begin;
                }
                line_width += token.width;
                after_newline = false;
                continue;
            }

            if (line_started && line_width + token.width > max_width)
            {
                emit_wrapped_line();
                reset_line(token.begin, true);
                after_newline = false;
            }
            if (!line_started)
            {
                line_started  = true;
                line_begin    = token.begin;
                line_width    = token.width;
                line_trim_end = token.end;
            }
            else
            {
                line_width += token.width;
                line_trim_end = token.end;
            }
            after_newline = false;
        }

        if (line_started || lines.empty() || after_newline)
            emit_line();
        return lines;
    }

    std::vector<std::string> m_glyphs;
    std::vector<Token> m_tokens;
    std::vector<Line> m_lines;
    std::vector<std::pair<int, int>> selection_rows_;
    int m_natural_width               = 0;
    int m_asked_width                 = 1;
    int m_required_lines              = 1;
    int m_wrapped_width               = -1;
    bool m_need_iteration             = true;
    std::size_t selection_first_line_ = 0;
};

inline ftxui::Element longtext(std::string_view text)
{
    return std::make_shared<LongText>(text);
}

} // namespace mentor::tui
