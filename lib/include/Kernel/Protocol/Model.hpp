#pragma once

#include "Base/View/View.hpp"
#include <bit>
#include <cstdint>
#include <string>
#include <vector>

// We do not expose these data outside the kernel. If an
// external program needs access, it should use a view.

namespace mentor::kernel
{

struct TestInfo
{
    std::string name;
    std::string author;
    std::string description;
    uint32_t mode;
    uint32_t id;
    uint32_t score;

    TestInfoView toView(uint32_t question_count) const noexcept
    {
        TestInfoView view;
        view.name           = name;
        view.author         = author;
        view.description    = description;
        view.mode           = static_cast<TestMode>(mode);
        view.id             = id;
        view.score          = score;
        view.question_count = question_count;
        return view;
    }
};

struct ChoiceQuestion
{
    std::string stem;
    std::string hint;
    std::string solution;
    std::vector<std::string> options;
    uint32_t answer;
    uint32_t id;
    uint32_t score;

    ChoiceViewPair toViewPair() const noexcept
    {
        ChoiceViewPair view_pair;
        auto &[cqv, ceqv] = view_pair;
        cqv.stem          = stem;
        cqv.hint          = hint;
        cqv.solution      = solution;
        cqv.id            = id;
        cqv.score         = score;
        ceqv.options      = options;
        ceqv.is_multiple  = std::popcount(answer) > 1;
        return view_pair;
    }

    std::string formatAnswer() const noexcept
    {
        std::string result;
        for (uint32_t i = 0; i < 32; ++i)
        {
            if ((answer >> i) & 1u)
            {
                if (!result.empty())
                    result += "、";
                result += options[i];
            }
        }
        return result;
    }
};

struct EssayQuestion
{
    std::string stem;
    std::string hint;
    std::string solution;
    std::vector<std::string> answers;
    uint32_t id;
    uint32_t score;

    EssayViewPair toViewPair() const noexcept
    {
        EssayViewPair view_pair;
        auto &[cqv, eeqv] = view_pair;
        cqv.stem          = stem;
        cqv.hint          = hint;
        cqv.solution      = solution;
        cqv.id            = id;
        cqv.score         = score;
        eeqv.target       = answers.size();
        return view_pair;
    }
};

} // namespace mentor::kernel
