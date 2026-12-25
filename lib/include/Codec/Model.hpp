#pragma once

#include "Kernel/Protocol/Model.hpp"
#include <concepts>
#include <nlohmann/json.hpp>
#include <optional>

namespace mentor::codec
{

std::optional<kernel::TestInfo> decodeTestInfo(const nlohmann::json &) noexcept;
std::optional<kernel::ChoiceQuestion> decodeChoiceQuestion(const nlohmann::json &) noexcept;
std::optional<kernel::EssayQuestion> decodeEssayQuestion(const nlohmann::json &) noexcept;

template <typename Info>
concept IsTestInfo = std::same_as<Info, kernel::TestInfo>;

template <typename Question>
concept IsQuestion = std::same_as<Question, kernel::ChoiceQuestion> ||
                     std::same_as<Question, kernel::EssayQuestion>;

template <typename Info>
std::optional<Info> decode(const nlohmann::json &j) noexcept
    requires IsTestInfo<Info>
{
    return decodeTestInfo(j);
}

template <typename Question>
std::optional<Question> decode(const nlohmann::json &j) noexcept
    requires IsQuestion<Question>
{
    // every question should at least have id, stem and type
    if (!j.contains("id") || !j.contains("stem") || !j.contains("type"))
        return std::nullopt;

    if constexpr (std::is_same_v<kernel::ChoiceQuestion, Question>)
        return decodeChoiceQuestion(j);
    else
        return decodeEssayQuestion(j);
}

} // namespace mentor::codec
