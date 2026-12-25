#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace mentor
{

enum class TestMode : uint32_t
{
    unspecified,
    practice,
    test
};

struct TestInfoView
{
    std::string_view name;
    std::string_view author;
    std::string_view description;
    TestMode mode;
    uint32_t id;
    uint32_t score;
    uint32_t question_count;

    bool empty() const noexcept
    {
        return name.empty();
    }

    void clear() noexcept
    {
        name           = std::string_view{};
        author         = std::string_view{};
        description    = std::string_view{};
        mode           = TestMode::unspecified;
        id             = 0;
        score          = 0;
        question_count = 0;
    }
};

enum class QuestionType : uint32_t
{
    unknown,
    choice,
    essay
};

struct CommonQuestionView;
struct ChoiceExtraQuestionView;
struct EssayExtraQuestionView;

using ChoiceViewPair = std::pair<CommonQuestionView, ChoiceExtraQuestionView>;
using EssayViewPair  = std::pair<CommonQuestionView, EssayExtraQuestionView>;

struct CommonQuestionView
{
    std::string_view stem;
    std::string_view hint;
    std::string_view solution;
    uint32_t id;
    uint32_t score;

    bool empty() const noexcept
    {
        return stem.empty();
    }

    void clear() noexcept
    {
        stem     = std::string_view{};
        hint     = std::string_view{};
        solution = std::string_view{};
        id       = 0;
        score    = 0;
    }
};

struct ChoiceExtraQuestionView
{
    std::span<const std::string> options;
    bool is_multiple;

    bool empty() const noexcept
    {
        return options.empty();
    }

    void clear() noexcept
    {
        options = {};
    }
};

struct ChoiceQuestionView
{
};

struct EssayExtraQuestionView
{
    uint32_t target = 0xffffffffu;

    bool empty() const noexcept
    {
        return target == 0xffffffffu;
    }

    void clear() noexcept
    {
        target = 0xffffffffu;
    }
};

struct EssayQuestionView
{
};

} // namespace mentor
