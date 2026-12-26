#include <gtest/gtest.h>

#include <cstring>
#include <string_view>
#include <type_traits>
#include <utility>

#include "conversation/response.hpp"

// ---------------------------------------------------------------------------
// Type traits
// ---------------------------------------------------------------------------

TEST(ResponseTraits, IsMoveOnlyAndNotDefaultConstructible) {
    static_assert(!std::is_copy_constructible_v<response_t>);
    static_assert(!std::is_copy_assignable_v<response_t>);
    static_assert(std::is_move_constructible_v<response_t>);
    static_assert(std::is_move_assignable_v<response_t>);
    static_assert(!std::is_default_constructible_v<response_t>);
    static_assert(std::is_destructible_v<response_t>);
}

// ---------------------------------------------------------------------------
// Construction by response type
// ---------------------------------------------------------------------------

TEST(ResponseConstruction, ServerAck) {
    response_t resp(resp_type_e::SERVER_ACK);

    EXPECT_EQ(resp.get_type(), resp_type_e::SERVER_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("SERVER_ACK"));
}

TEST(ResponseConstruction, ClientAck) {
    response_t resp(resp_type_e::CLIENT_ACK);

    EXPECT_EQ(resp.get_type(), resp_type_e::CLIENT_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("N_ACK"));
}

TEST(ResponseConstruction, RoleAnswer) {
    response_t resp(resp_type_e::ROLE_ANSWER);

    EXPECT_EQ(resp.get_type(), resp_type_e::ROLE_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("ROLE_ANS;"));
}

TEST(ResponseConstruction, FileMetaAnswer) {
    response_t resp(resp_type_e::FILE_META_ANSWER);

    EXPECT_EQ(resp.get_type(), resp_type_e::FILE_META_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("FILE_META_ANS;"));
}

TEST(ResponseConstruction, DiffAnswer) {
    response_t resp(resp_type_e::DIFF_ANSWER);

    EXPECT_EQ(resp.get_type(), resp_type_e::DIFF_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("DIFF_ANS;"));
}

TEST(ResponseConstruction, FinAck) {
    response_t resp(resp_type_e::FIN_ACK);

    EXPECT_EQ(resp.get_type(), resp_type_e::FIN_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("FIN_ACK"));
}

TEST(ResponseConstruction, UnknownAnswerThrows) {
    EXPECT_THROW(response_t(resp_type_e::UNKNOWN_ANSWER), std::runtime_error);
}

// ---------------------------------------------------------------------------
// resp_type_to_header
// ---------------------------------------------------------------------------

TEST(ResponseHeaderMapping, MapsEveryTypeToString) {
    response_t probe(resp_type_e::SERVER_ACK);  // any valid type serves as a probe

    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::SERVER_ACK), "SERVER_ACK");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::CLIENT_ACK), "N_ACK");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::ROLE_ANSWER), "ROLE_ANS;");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::FILE_META_ANSWER), "FILE_META_ANS;");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::DIFF_ANSWER), "DIFF_ANS;");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::FIN_ACK), "FIN_ACK");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::UNKNOWN_ANSWER), "UNKNOWN");
    EXPECT_EQ(probe.resp_type_to_header(resp_type_e::MAX_RESPONSE_NUM), "UNKNOWN");
}

// ---------------------------------------------------------------------------
// append_to_payload / reset_extra_payload
// ---------------------------------------------------------------------------

TEST(ResponseAppend, AppendsToPayload) {
    response_t resp(resp_type_e::SERVER_ACK);
    resp.append_to_payload("extra");

    EXPECT_EQ(resp.payload(), std::string_view("SERVER_ACKextra"));
}

TEST(ResponseResetExtra, TruncatesAppendedContent) {
    response_t resp(resp_type_e::SERVER_ACK);
    resp.append_to_payload("extra");

    // The appended content is removed and only the header remains.
    EXPECT_EQ(resp.reset_extra_payload(), true);
    EXPECT_EQ(resp.payload(), std::string_view("SERVER_ACK"));
}

TEST(ResponseResetExtra, NoOpWhenNothingAppended) {
    response_t resp(resp_type_e::SERVER_ACK);

    EXPECT_EQ(resp.reset_extra_payload(), true);
    EXPECT_EQ(resp.payload(), std::string_view("SERVER_ACK"));
}

// ---------------------------------------------------------------------------
// Construction from raw data
// ---------------------------------------------------------------------------

TEST(ResponseFromRaw, ParsesServerAck) {
    const char* raw = "SERVER_ACK";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::SERVER_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("SERVER_ACK"));
}

TEST(ResponseFromRaw, ParsesClientAck) {
    const char* raw = "N_ACK";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::CLIENT_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("N_ACK"));
}

TEST(ResponseFromRaw, ParsesRoleAnswerHeaderOnly) {
    const char* raw = "ROLE_ANS;";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::ROLE_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("ROLE_ANS;"));
}

TEST(ResponseFromRaw, ParsesRoleAnswerWithExtraPayload) {
    const char* raw = "ROLE_ANS;192.168.0.1:1000;";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::ROLE_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view(raw));
}

TEST(ResponseFromRaw, ParsesFileMetaAnswer) {
    const char* raw = "FILE_META_ANS;";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::FILE_META_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("FILE_META_ANS;"));
}

TEST(ResponseFromRaw, ParsesDiffAnswer) {
    const char* raw = "DIFF_ANS;";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::DIFF_ANSWER);
    EXPECT_EQ(resp.payload(), std::string_view("DIFF_ANS;"));
}

TEST(ResponseFromRaw, ParsesFinAck) {
    const char* raw = "FIN_ACK";
    response_t resp(raw, std::strlen(raw));

    EXPECT_EQ(resp.get_type(), resp_type_e::FIN_ACK);
    EXPECT_EQ(resp.payload(), std::string_view("FIN_ACK"));
}

TEST(ResponseFromRaw, UnknownHeaderYieldsUnknownType) {
    response_t resp("GARBAGE", std::strlen("GARBAGE"));

    EXPECT_EQ(resp.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(resp.payload().empty());
}

TEST(ResponseFromRaw, NullDataThrows) {
    EXPECT_THROW(response_t(nullptr, 10), std::runtime_error);
}

TEST(ResponseFromRaw, ZeroMaxSizeThrows) {
    EXPECT_THROW(response_t("SERVER_ACK", 0), std::runtime_error);
}

TEST(ResponseFromRaw, EmptyStringThrows) {
    EXPECT_THROW(response_t("", 10), std::runtime_error);
}

// ---------------------------------------------------------------------------
// Move semantics
// ---------------------------------------------------------------------------

TEST(ResponseMove, MoveConstructorTransfersState) {
    response_t src(resp_type_e::SERVER_ACK);
    response_t dst(std::move(src));

    EXPECT_EQ(dst.get_type(), resp_type_e::SERVER_ACK);
    EXPECT_EQ(dst.payload(), std::string_view("SERVER_ACK"));

    EXPECT_EQ(src.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(src.payload().empty());
}

TEST(ResponseMove, MoveConstructorTransfersStateAndExtra) {
    response_t src(resp_type_e::SERVER_ACK);
    src.append_to_payload("extra");
    response_t dst(std::move(src));

    EXPECT_EQ(dst.get_type(), resp_type_e::SERVER_ACK);
    EXPECT_EQ(dst.payload(), std::string_view("SERVER_ACKextra"));
    EXPECT_EQ(dst.get_extra_payload_idx(), 10);

    EXPECT_EQ(src.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(src.payload().empty());
    EXPECT_EQ(src.get_extra_payload_idx(), 0);
}

TEST(ResponseMove, MoveAssignmentTransfersState) {
    response_t src(resp_type_e::FIN_ACK);
    response_t dst(resp_type_e::SERVER_ACK);

    dst = std::move(src);

    EXPECT_EQ(dst.get_type(), resp_type_e::FIN_ACK);
    EXPECT_EQ(dst.payload(), std::string_view("FIN_ACK"));

    EXPECT_EQ(src.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(src.payload().empty());
}

TEST(ResponseMove, MoveAssignmentTransfersStateAndExtra) {
    response_t src(resp_type_e::FIN_ACK);
    src.append_to_payload("extra");
    response_t dst(resp_type_e::SERVER_ACK);

    dst = std::move(src);

    EXPECT_EQ(dst.get_type(), resp_type_e::FIN_ACK);
    EXPECT_EQ(dst.payload(), std::string_view("FIN_ACKextra"));
    EXPECT_EQ(dst.get_extra_payload_idx(), 7);

    EXPECT_EQ(src.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(src.payload().empty());
    EXPECT_EQ(src.get_extra_payload_idx(), 0);
}

// ---------------------------------------------------------------------------
// clear
// ---------------------------------------------------------------------------

TEST(ResponseClear, ResetsAll) {
    response_t resp(resp_type_e::SERVER_ACK);
    resp.clear();

    EXPECT_EQ(resp.get_type(), resp_type_e::UNKNOWN_ANSWER);
    EXPECT_TRUE(resp.payload().empty());
    EXPECT_EQ(resp.get_extra_payload_idx(), 0);
}
