#pragma once

#include "Kernel/Protocol/TestFile.hpp"

namespace mentor::codec
{

std::optional<kernel::TestFile> decodeTestFile(const nlohmann::json &) noexcept;

template <typename File>
concept IsTestFile = std::same_as<File, kernel::TestFile>;

template <typename File>
std::optional<File> decode(const nlohmann::json &j) noexcept
    requires IsTestFile<File>
{
    return decodeTestFile(j);
}

} // namespace mentor::codec
