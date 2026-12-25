#include "Codec/TestFile.hpp"
#include "Codec/Model.hpp"

namespace mentor::codec
{

std::optional<kernel::TestFile> decodeTestFile(const nlohmann::json &j) noexcept
{
    if (!j.contains("questions"))
        return std::nullopt;

    auto ti = codec::decode<kernel::TestInfo>(j);
    if (!ti)
        return std::nullopt;

    kernel::TestFile tf;
    tf.info      = *ti;
    tf.questions = j["questions"];
    return tf;
}

} // namespace mentor::codec
