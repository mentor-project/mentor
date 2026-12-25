#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "Event/LoadTestFile.hpp"
#include "Event/RequestQuestion.hpp"
#include "Kernel/Kernel.hpp"
#include "Service/FileService.hpp"
#include <doctest/doctest.h>
#include <memory>

using namespace mentor;
using namespace mentor::kernel;
using namespace mentor::service;
using namespace mentor::event;

TEST_CASE("testing kernel request question")
{
    FileService fs;
    Kernel k(fs);

    {
        auto fid      = fs.readJsonFile("test_file_valid.json");
        auto payload  = std::make_unique<LoadTestFile>(fid);
        auto response = k.handle(toEvent(EventType::load_test_file, payload));
    }

    SUBCASE("request choice question")
    {
        auto payload  = std::make_unique<RequestQuestion>(0);
        auto response = k.handle(toEvent(EventType::request_question, payload));
        CHECK(response.type == ResponseType::post_question_succeed);
        auto handle = response.payload.get<QuestionHandle *>();

        {
            auto q = k.tryGetQuestionView<EssayQuestionView>(*handle);
            CHECK(!q);
        }

        auto q              = k.tryGetQuestionView<ChoiceQuestionView>(*handle);
        auto &[common, ext] = *q;
        CHECK(common.id == 1);
        CHECK(common.stem == "s");
        CHECK(common.score == 10);
        CHECK(common.hint == "h");
        CHECK(common.solution == "sol");
        CHECK(ext.options[0] == "op1");
        CHECK(ext.options[1] == "op2");
    }

    SUBCASE("request essay question")
    {
        auto payload  = std::make_unique<RequestQuestion>(1);
        auto response = k.handle(toEvent(EventType::request_question, payload));
        CHECK(response.type == ResponseType::post_question_succeed);
        auto handle = response.payload.get<QuestionHandle *>();

        {
            auto q = k.tryGetQuestionView<ChoiceQuestionView>(*handle);
            CHECK(!q);
        }

        auto q              = k.tryGetQuestionView<EssayQuestionView>(*handle);
        auto &[common, ext] = *q;
        CHECK(common.id == 1u);
        CHECK(common.stem == "s");
        CHECK(common.score == 10u);
        CHECK(common.hint == "h");
        CHECK(common.solution == "sol");
        CHECK(ext.target == 2);
    }
}
