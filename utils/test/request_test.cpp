#include <gtest/gtest.h>

#include <cstring>
#include <string_view>
#include <type_traits>
#include <utility>

#include "conversation/request.hpp"

// ---------------------------------------------------------------------------
// Type traits
// ---------------------------------------------------------------------------

TEST(RequestTraits, IsMoveOnlyAndNotDefaultConstructible) {
    static_assert(!std::is_copy_constructible_v<request_t>);
    static_assert(!std::is_copy_assignable_v<request_t>);
    static_assert(std::is_move_constructible_v<request_t>);
    static_assert(std::is_move_assignable_v<request_t>);
    static_assert(!std::is_default_constructible_v<request_t>);
    static_assert(std::is_destructible_v<request_t>);
}

// ---------------------------------------------------------------------------
// Construction by request type
// ---------------------------------------------------------------------------

TEST(RequestConstruction, HelloServerBuildsHeaderOnly) {
    request_t req(req_type_e::HELLO_SERVER);

    EXPECT_EQ(req.get_type(), req_type_e::HELLO_SERVER);
    EXPECT_EQ(req.payload(), std::string_view("SYN_SERVER"));
    EXPECT_EQ(req.get_first_header_size(), 10u);
}

TEST(RequestConstruction, HelloNeighborBuildsHeaderOnly) {
    request_t req(req_type_e::HELLO_NEIGHBOR);

    EXPECT_EQ(req.get_type(), req_type_e::HELLO_NEIGHBOR);
    EXPECT_EQ(req.payload(), std::string_view("SYN_N"));
    EXPECT_EQ(req.get_first_header_size(), 5u);
}

TEST(RequestConstruction, RoleRequestAppendsGroupId) {
    request_t req(req_type_e::ROLE_REQUEST, 27);

    EXPECT_EQ(req.get_type(), req_type_e::ROLE_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view("ROLE_REQ;grp_id=27;"));
    EXPECT_EQ(req.get_first_header_size(), 8u);
}

TEST(RequestConstruction, RoleRequestDefaultsGroupIdToZero) {
    request_t req(req_type_e::ROLE_REQUEST);

    EXPECT_EQ(req.get_type(), req_type_e::ROLE_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view("ROLE_REQ;grp_id=0;"));
    EXPECT_EQ(req.get_first_header_size(), 8u);
}

TEST(RequestConstruction, FileMetaRequestBuildsHeaderOnly) {
    request_t req(req_type_e::FILE_META_REQUEST);

    EXPECT_EQ(req.get_type(), req_type_e::FILE_META_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view("FILE_META_REQ"));
    EXPECT_EQ(req.get_first_header_size(), 13u);
}

TEST(RequestConstruction, DiffRequestBuildsHeaderOnly) {
    request_t req(req_type_e::DIFF_REQUEST);

    EXPECT_EQ(req.get_type(), req_type_e::DIFF_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view("DIFF_REQ"));
    EXPECT_EQ(req.get_first_header_size(), 8u);
}

TEST(RequestConstruction, FinRequestBuildsHeaderOnly) {
    request_t req(req_type_e::FIN_REQUEST);

    EXPECT_EQ(req.get_type(), req_type_e::FIN_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view("FIN_REQ"));
    EXPECT_EQ(req.get_first_header_size(), 7u);
}

TEST(RequestConstruction, UnknownRequestThrows) {
    EXPECT_THROW(request_t(req_type_e::UNKNOWN_REQUEST), std::runtime_error);
}

// ---------------------------------------------------------------------------
// req_type_to_header
// ---------------------------------------------------------------------------

TEST(RequestHeaderMapping, MapsEveryTypeToString) {
    request_t probe(req_type_e::HELLO_SERVER);  // any valid type serves as a probe

    EXPECT_EQ(probe.req_type_to_header(req_type_e::HELLO_SERVER), "SYN_SERVER");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::HELLO_NEIGHBOR), "SYN_N");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::ROLE_REQUEST), "ROLE_REQ");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::FILE_META_REQUEST), "FILE_META_REQ");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::DIFF_REQUEST), "DIFF_REQ");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::FIN_REQUEST), "FIN_REQ");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::UNKNOWN_REQUEST), "UNKNOWN");
    EXPECT_EQ(probe.req_type_to_header(req_type_e::MAX_REQUEST_NUM), "UNKNOWN");
}

// ---------------------------------------------------------------------------
// is_server_request
// ---------------------------------------------------------------------------

TEST(RequestServerFlag, ServerTypesReturnTrue) {
    EXPECT_TRUE(request_t(req_type_e::HELLO_SERVER).is_server_request());
    EXPECT_TRUE(request_t(req_type_e::ROLE_REQUEST).is_server_request());
    EXPECT_TRUE(request_t(req_type_e::FIN_REQUEST).is_server_request());
}

TEST(RequestServerFlag, ClientTypesReturnFalse) {
    EXPECT_FALSE(request_t(req_type_e::HELLO_NEIGHBOR).is_server_request());
    EXPECT_FALSE(request_t(req_type_e::FILE_META_REQUEST).is_server_request());
    EXPECT_FALSE(request_t(req_type_e::DIFF_REQUEST).is_server_request());
}

// ---------------------------------------------------------------------------
// parse_group_id
// ---------------------------------------------------------------------------

TEST(RequestParseGroupId, ExtractsGroupIdFromRoleRequest) {
    request_t req(req_type_e::ROLE_REQUEST, 42);
    EXPECT_EQ(req.parse_group_id(), 42u);
}

TEST(RequestParseGroupId, ExtractsZeroGroupId) {
    request_t req(req_type_e::ROLE_REQUEST, 0);
    EXPECT_EQ(req.parse_group_id(), 0u);
}

TEST(RequestParseGroupId, ExtractsLargeGroupId) {
    request_t req(req_type_e::ROLE_REQUEST, 0x7FFFFFFFu);
    EXPECT_EQ(req.parse_group_id(), 0x7FFFFFFFu);
}

TEST(RequestParseGroupId, ReturnsInvalidWithoutGroupHeader) {
    request_t req(req_type_e::HELLO_SERVER);
    EXPECT_EQ(req.parse_group_id(), INVALID_GROUP_ID_VALUE);
}

// ---------------------------------------------------------------------------
// Construction from raw data
// ---------------------------------------------------------------------------

TEST(RequestFromRaw, ParsesHelloServer) {
    const char* raw = "SYN_SERVER";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::HELLO_SERVER);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 10u);
}

TEST(RequestFromRaw, ParsesHelloNeighbor) {
    const char* raw = "SYN_N";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::HELLO_NEIGHBOR);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 5u);
}

TEST(RequestFromRaw, ParsesRoleRequestAndGroupId) {
    const char* raw = "ROLE_REQ;grp_id=777;";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::ROLE_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 8u);
    EXPECT_EQ(req.parse_group_id(), 777u);
}

TEST(RequestFromRaw, ParsesFileMetaRequest) {
    const char* raw = "FILE_META_REQ";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::FILE_META_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 13u);
}

TEST(RequestFromRaw, ParsesDiffRequest) {
    const char* raw = "DIFF_REQ";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::DIFF_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 8u);
}

TEST(RequestFromRaw, ParsesFinRequest) {
    const char* raw = "FIN_REQ";
    request_t req(raw, std::strlen(raw));

    EXPECT_EQ(req.get_type(), req_type_e::FIN_REQUEST);
    EXPECT_EQ(req.payload(), std::string_view(raw));
    EXPECT_EQ(req.get_first_header_size(), 7u);
}

TEST(RequestFromRaw, UnknownHeaderYieldsUnknownType) {
    request_t req("GARBAGE", std::strlen("GARBAGE"));

    EXPECT_EQ(req.get_type(), req_type_e::UNKNOWN_REQUEST);
    EXPECT_TRUE(req.payload().empty());
    EXPECT_EQ(req.get_first_header_size(), 0u);
}

TEST(RequestFromRaw, NullDataThrows) {
    EXPECT_THROW(request_t(nullptr, 10), std::runtime_error);
}

TEST(RequestFromRaw, ZeroMaxSizeThrows) {
    EXPECT_THROW(request_t("SYN_SERVER", 0), std::runtime_error);
}

TEST(RequestFromRaw, EmptyStringThrows) {
    EXPECT_THROW(request_t("", 10), std::runtime_error);
}

// ---------------------------------------------------------------------------
// Move semantics
// ---------------------------------------------------------------------------

TEST(RequestMove, MoveConstructorTransfersState) {
    request_t src(req_type_e::ROLE_REQUEST, 5);
    request_t dst(std::move(src));

    EXPECT_EQ(dst.get_type(), req_type_e::ROLE_REQUEST);
    EXPECT_EQ(dst.payload(), std::string_view("ROLE_REQ;grp_id=5;"));
    EXPECT_EQ(dst.get_first_header_size(), 8u);

    EXPECT_EQ(src.get_type(), req_type_e::UNKNOWN_REQUEST);
    EXPECT_TRUE(src.payload().empty());
    EXPECT_EQ(src.get_first_header_size(), 0u);
}

TEST(RequestMove, MoveAssignmentTransfersState) {
    request_t src(req_type_e::HELLO_NEIGHBOR);
    request_t dst(req_type_e::HELLO_SERVER);

    dst = std::move(src);

    EXPECT_EQ(dst.get_type(), req_type_e::HELLO_NEIGHBOR);
    EXPECT_EQ(dst.payload(), std::string_view("SYN_N"));
    EXPECT_EQ(dst.get_first_header_size(), 5u);

    EXPECT_EQ(src.get_type(), req_type_e::UNKNOWN_REQUEST);
    EXPECT_TRUE(src.payload().empty());
    EXPECT_EQ(src.get_first_header_size(), 0u);
}

// ---------------------------------------------------------------------------
// clear
// ---------------------------------------------------------------------------

TEST(RequestClear, ResetsAllState) {
    request_t req(req_type_e::ROLE_REQUEST, 5);
    req.clear();

    EXPECT_EQ(req.get_type(), req_type_e::UNKNOWN_REQUEST);
    EXPECT_TRUE(req.payload().empty());
    EXPECT_EQ(req.get_first_header_size(), 0u);
}
