#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <type_traits>

#include "connection_storage.hpp"

namespace {

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Builds a connection of any `T` (connection_t, server_connection_t or
// client_connection_t) with the given IPv4 tuple. The union members are
// public, so the fields are set directly. This keeps the tests independent
// from the socket/network machinery.
template <typename T>
T make_conn(uint32_t src_addr, uint16_t src_port, uint32_t dst_addr, uint16_t dst_port) {
    T conn;
    conn.m_ipv = ipv_t::IP_V4;
    conn.m_src_addr_v4 = src_addr;
    conn.m_src_port_v4 = src_port;
    conn.m_dst_addr_v4 = dst_addr;
    conn.m_dst_port_v4 = dst_port;
    return conn;
}

// Builds a *filled* connection_view_t matching the IPv4 tuple above. Filled
// views are what `find`/`check` use for their transparent (heterogeneous)
// lookups against the stored connections.
connection_view_t make_view(uint32_t src_addr, uint16_t src_port, uint32_t dst_addr, uint16_t dst_port) {
    return connection_view_t(connection_view_t::info_v4{0, src_addr, dst_addr, src_port, dst_port});
}

// The template is meant to be instantiated with the concrete connection
// types. `client_connection_t` prints on construction, so it is covered by a
// dedicated test instead of the whole typed suite to keep the output clean.
using StorageTypes = ::testing::Types<connection_t, server_connection_t>;

}  // namespace

// ---------------------------------------------------------------------------
// Typed test fixture: every case runs against both `connection_t` and
// `server_connection_t` as the stored element type.
// ---------------------------------------------------------------------------

template <typename T>
class ConnectionStorageTest : public ::testing::Test {
protected:
    connection_storage_t<T> storage;
};

TYPED_TEST_SUITE(ConnectionStorageTest, StorageTypes);

// ---------------------------------------------------------------------------
// Construction / empty state
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, IsEmptyByDefault) {
    EXPECT_TRUE(this->storage.is_empty());
    EXPECT_EQ(this->storage.get_size_of_group(0), 0u);
    EXPECT_EQ(this->storage.get_groups().size(), 0u);
    EXPECT_EQ(this->storage.get_memberships().size(), 0u);
    EXPECT_TRUE(this->storage.get_neighbors_by_gid(0) == nullptr);
}

// ---------------------------------------------------------------------------
// add_conn
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, AddConnToNewGroupSucceeds) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 42;

    EXPECT_TRUE(this->storage.add_conn(conn, gid));
    EXPECT_FALSE(this->storage.is_empty());
    EXPECT_EQ(this->storage.get_size_of_group(gid), 1u);
    EXPECT_TRUE(this->storage.check(conn));
}

TYPED_TEST(ConnectionStorageTest, AddConnPopulatesGroupsAndMemberships) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    this->storage.add_conn(conn, gid);

    const auto& groups = this->storage.get_groups();
    ASSERT_EQ(groups.size(), 1u);
    ASSERT_EQ(groups.count(gid), 1u);
    ASSERT_EQ(groups.at(gid).size(), 1u);
    EXPECT_EQ(groups.at(gid).count(conn), 1u);

    const auto& memberships = this->storage.get_memberships();
    ASSERT_EQ(memberships.size(), 1u);
    ASSERT_EQ(memberships.count(conn), 1u);
    EXPECT_EQ(memberships.at(conn), gid);
}

TYPED_TEST(ConnectionStorageTest, AddDuplicateConnReturnsFalse) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    EXPECT_TRUE(this->storage.add_conn(conn, gid));
    EXPECT_FALSE(this->storage.add_conn(conn, gid));

    EXPECT_EQ(this->storage.get_size_of_group(gid), 1u);
    EXPECT_EQ(this->storage.get_memberships().size(), 1u);
}

TYPED_TEST(ConnectionStorageTest, AddConnAlreadyInAnotherGroupReturnsFalse) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid1 = 7;
    const group_t gid2 = 8;

    EXPECT_TRUE(this->storage.add_conn(conn, gid1));
    EXPECT_FALSE(this->storage.add_conn(conn, gid2));

    // The connection must stay in its original group and no new group created.
    EXPECT_EQ(this->storage.get_memberships().at(conn), gid1);
    EXPECT_EQ(this->storage.get_groups().count(gid2), 0u);
    EXPECT_EQ(this->storage.get_size_of_group(gid2), 0u);
}

TYPED_TEST(ConnectionStorageTest, AddMultipleConnsToSameGroup) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2001);
    Conn conn3 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);
    const group_t gid = 7;

    EXPECT_TRUE(this->storage.add_conn(conn1, gid));
    EXPECT_TRUE(this->storage.add_conn(conn2, gid));
    EXPECT_TRUE(this->storage.add_conn(conn3, gid));

    EXPECT_EQ(this->storage.get_size_of_group(gid), 3u);
    EXPECT_EQ(this->storage.get_groups().size(), 1u);
    EXPECT_EQ(this->storage.get_memberships().size(), 3u);
}

TYPED_TEST(ConnectionStorageTest, AddDistinctConnsToDistinctGroups) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);

    EXPECT_TRUE(this->storage.add_conn(conn1, 1));
    EXPECT_TRUE(this->storage.add_conn(conn2, 2));

    EXPECT_EQ(this->storage.get_groups().size(), 2u);
    EXPECT_EQ(this->storage.get_memberships().size(), 2u);
    EXPECT_EQ(this->storage.get_memberships().at(conn1), 1u);
    EXPECT_EQ(this->storage.get_memberships().at(conn2), 2u);
}

// ---------------------------------------------------------------------------
// del_conn
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, DelExistingConnSucceeds) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    this->storage.add_conn(conn, gid);
    EXPECT_TRUE(this->storage.del_conn(conn));
    EXPECT_TRUE(this->storage.is_empty());
}

TYPED_TEST(ConnectionStorageTest, DelConnRemovesGroupWhenEmpty) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    this->storage.add_conn(conn, gid);
    this->storage.del_conn(conn);

    EXPECT_EQ(this->storage.get_groups().count(gid), 0u);
    EXPECT_TRUE(this->storage.get_neighbors_by_gid(gid) == nullptr);
}

TYPED_TEST(ConnectionStorageTest, DelNonExistentConnReturnsFalse) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn missing = make_conn<Conn>(0x0A000009, 9000, 0x0A00000A, 10000);
    const group_t gid = 7;

    this->storage.add_conn(conn, gid);
    EXPECT_FALSE(this->storage.del_conn(missing));
    EXPECT_FALSE(this->storage.is_empty());
    EXPECT_EQ(this->storage.get_size_of_group(gid), 1u);
}

TYPED_TEST(ConnectionStorageTest, DelConnKeepsOtherMembers) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);
    const group_t gid = 7;

    this->storage.add_conn(conn1, gid);
    this->storage.add_conn(conn2, gid);

    EXPECT_TRUE(this->storage.del_conn(conn1));

    EXPECT_EQ(this->storage.get_groups().count(gid), 1u);
    EXPECT_EQ(this->storage.get_size_of_group(gid), 1u);
    EXPECT_FALSE(this->storage.check(conn1));
    EXPECT_TRUE(this->storage.check(conn2));
    EXPECT_EQ(this->storage.get_memberships().at(conn2), gid);
}

// ---------------------------------------------------------------------------
// clear
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, ClearEmptiesStorage) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);

    this->storage.add_conn(conn1, 1);
    this->storage.add_conn(conn2, 2);

    this->storage.clear();

    EXPECT_TRUE(this->storage.is_empty());
    EXPECT_EQ(this->storage.get_groups().size(), 0u);
    EXPECT_EQ(this->storage.get_memberships().size(), 0u);
}

// ---------------------------------------------------------------------------
// find / check
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, FindByMatchingViewSucceeds) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 42;

    this->storage.add_conn(conn, gid);

    auto [it, exists] = this->storage.find(make_view(0x0A000001, 1000, 0x0A000002, 2000));

    EXPECT_TRUE(exists);
    if (exists) {
        EXPECT_TRUE(it->first == conn);
        EXPECT_EQ(it->second, gid);
    }
}

TYPED_TEST(ConnectionStorageTest, FindByAbsentViewReturnsFalse) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);

    this->storage.add_conn(conn, 42);

    auto [it, exists] = this->storage.find(make_view(0x0B000001, 1, 0x0B000002, 2));

    EXPECT_FALSE(exists);
}

TYPED_TEST(ConnectionStorageTest, FindByUnfilledViewReturnsFalse) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);

    this->storage.add_conn(conn, 42);

    connection_view_t unfilled;  // never filled
    auto [it, exists] = this->storage.find(unfilled);

    EXPECT_FALSE(exists);
}

TYPED_TEST(ConnectionStorageTest, CheckByView) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);

    this->storage.add_conn(conn, 42);

    EXPECT_TRUE(this->storage.check(make_view(0x0A000001, 1000, 0x0A000002, 2000)));
    EXPECT_FALSE(this->storage.check(make_view(0x0B000001, 1, 0x0B000002, 2)));
}

TYPED_TEST(ConnectionStorageTest, CheckByConn) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn other = make_conn<Conn>(0x0B000001, 1, 0x0B000002, 2);

    this->storage.add_conn(conn, 42);

    EXPECT_TRUE(this->storage.check(conn));
    EXPECT_FALSE(this->storage.check(other));
}

// ---------------------------------------------------------------------------
// get_size_of_group
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, GetSizeOfGroup) {
    using Conn = TypeParam;

    EXPECT_EQ(this->storage.get_size_of_group(1), 0u);
    EXPECT_EQ(this->storage.get_size_of_group(99), 0u);

    this->storage.add_conn(make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000), 1);
    this->storage.add_conn(make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000), 1);
    this->storage.add_conn(make_conn<Conn>(0x0A000005, 5000, 0x0A000006, 6000), 2);

    EXPECT_EQ(this->storage.get_size_of_group(1), 2u);
    EXPECT_EQ(this->storage.get_size_of_group(2), 1u);
    EXPECT_EQ(this->storage.get_size_of_group(99), 0u);
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, UpdateMovesConnToNewGroup) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);

    this->storage.add_conn(conn, 1);

    EXPECT_TRUE(this->storage.update(conn, 2));

    EXPECT_EQ(this->storage.get_memberships().at(conn), 2u);
    EXPECT_EQ(this->storage.get_groups().count(1), 0u);  // empty group removed
    EXPECT_EQ(this->storage.get_groups().count(2), 1u);
    EXPECT_EQ(this->storage.get_size_of_group(2), 1u);
}

TYPED_TEST(ConnectionStorageTest, UpdateMovesConnToExistingGroup) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);

    this->storage.add_conn(conn1, 1);
    this->storage.add_conn(conn2, 2);

    EXPECT_TRUE(this->storage.update(conn1, 2));

    EXPECT_EQ(this->storage.get_memberships().at(conn1), 2u);
    EXPECT_EQ(this->storage.get_size_of_group(2), 2u);
    EXPECT_EQ(this->storage.get_groups().count(1), 0u);
}

TYPED_TEST(ConnectionStorageTest, UpdateAddsConnWhenNotPresent) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    EXPECT_TRUE(this->storage.update(conn, gid));
    EXPECT_TRUE(this->storage.check(conn));
    EXPECT_EQ(this->storage.get_memberships().at(conn), gid);
}

TYPED_TEST(ConnectionStorageTest, UpdateToSameGroupKeepsConn) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 7;

    this->storage.add_conn(conn, gid);

    EXPECT_TRUE(this->storage.update(conn, gid));
    EXPECT_TRUE(this->storage.check(conn));
    EXPECT_EQ(this->storage.get_memberships().at(conn), gid);
    EXPECT_EQ(this->storage.get_size_of_group(gid), 1u);
}

// ---------------------------------------------------------------------------
// get_neighbors_by_gid
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, GetNeighborsByGidReturnsSet) {
    using Conn = TypeParam;
    Conn conn1 = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn conn2 = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);
    const group_t gid = 7;

    this->storage.add_conn(conn1, gid);
    this->storage.add_conn(conn2, gid);

    const auto* neighbors = this->storage.get_neighbors_by_gid(gid);
    ASSERT_TRUE(neighbors != nullptr);
    EXPECT_EQ(neighbors->size(), 2u);
    EXPECT_EQ(neighbors->count(conn1), 1u);
    EXPECT_EQ(neighbors->count(conn2), 1u);

    EXPECT_TRUE(this->storage.get_neighbors_by_gid(999) == nullptr);
}

// ---------------------------------------------------------------------------
// to_string
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, ToStringReflectsMemberships) {
    using Conn = TypeParam;
    Conn conn = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    const group_t gid = 42;

    this->storage.add_conn(conn, gid);

    const std::string repr = this->storage.to_string();
    EXPECT_NE(repr.find("memberships:"), std::string::npos);
    EXPECT_NE(repr.find("gid: 42"), std::string::npos);
    EXPECT_NE(repr.find("conn:"), std::string::npos);
}

// ---------------------------------------------------------------------------
// IPv6
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, HandlesIPv6Connections) {
    using Conn = TypeParam;

    Conn v6 = make_conn<Conn>(0, 0, 0, 0);
    v6.m_ipv = ipv_t::IP_V6;
    v6.m_src_addr_v6 = 0x20010DB800000001ULL;
    v6.m_dst_addr_v6 = 0x20010DB800000002ULL;
    v6.m_src_port_v6 = 1000;
    v6.m_dst_port_v6 = 2000;

    Conn v4 = make_conn<Conn>(0, 0, 0, 0);  // IPv4 with all-zero tuple

    EXPECT_TRUE(this->storage.add_conn(v6, 1));
    EXPECT_TRUE(this->storage.add_conn(v4, 2));

    EXPECT_EQ(this->storage.get_memberships().size(), 2u);
    EXPECT_EQ(this->storage.get_groups().size(), 2u);
    EXPECT_EQ(this->storage.get_memberships().at(v6), 1u);
    EXPECT_EQ(this->storage.get_memberships().at(v4), 2u);
}

// ---------------------------------------------------------------------------
// Mixed lifecycle
// ---------------------------------------------------------------------------

TYPED_TEST(ConnectionStorageTest, LifecycleSequence) {
    using Conn = TypeParam;
    Conn a = make_conn<Conn>(0x0A000001, 1000, 0x0A000002, 2000);
    Conn b = make_conn<Conn>(0x0A000003, 3000, 0x0A000004, 4000);
    Conn c = make_conn<Conn>(0x0A000005, 5000, 0x0A000006, 6000);

    EXPECT_TRUE(this->storage.add_conn(a, 1));
    EXPECT_TRUE(this->storage.add_conn(b, 1));
    EXPECT_TRUE(this->storage.add_conn(c, 2));
    EXPECT_EQ(this->storage.get_memberships().size(), 3u);

    EXPECT_TRUE(this->storage.update(a, 2));
    EXPECT_EQ(this->storage.get_size_of_group(1), 1u);
    EXPECT_EQ(this->storage.get_size_of_group(2), 2u);

    EXPECT_TRUE(this->storage.del_conn(b));
    EXPECT_EQ(this->storage.get_groups().count(1), 0u);
    EXPECT_EQ(this->storage.get_memberships().size(), 2u);

    this->storage.clear();
    EXPECT_TRUE(this->storage.is_empty());
}

// ---------------------------------------------------------------------------
// Non-templated extras: singleton, type traits, client_connection_t
// ---------------------------------------------------------------------------

TEST(ConnectionStorageSingleton, GetReturnsSameInstance) {
    auto& a = connection_storage_t<connection_t>::get();
    auto& b = connection_storage_t<connection_t>::get();

    EXPECT_EQ(&a, &b);

    a.clear();
}

TEST(ConnectionStorageSingleton, GetPersistsState) {
    auto& storage = connection_storage_t<connection_t>::get();
    storage.clear();

    connection_t conn = make_conn<connection_t>(0x0A000001, 1000, 0x0A000002, 2000);
    storage.add_conn(conn, 7);

    EXPECT_TRUE(connection_storage_t<connection_t>::get().check(conn));

    storage.clear();
}

TEST(ConnectionStorageTraits, IsNonCopyableAndNonMovable) {
    static_assert(!std::is_copy_constructible_v<connection_storage_t<connection_t>>);
    static_assert(!std::is_copy_assignable_v<connection_storage_t<connection_t>>);
    static_assert(!std::is_move_constructible_v<connection_storage_t<connection_t>>);
    static_assert(!std::is_move_assignable_v<connection_storage_t<connection_t>>);
}

TEST(ConnectionStorageClientConnection, WorksWithClientConnection) {
    connection_storage_t<client_connection_t> storage;
    client_connection_t conn = make_conn<client_connection_t>(0x0A000001, 1000, 0x0A000002, 2000);

    EXPECT_TRUE(storage.add_conn(conn, 7));
    EXPECT_TRUE(storage.check(conn));
    EXPECT_EQ(storage.get_size_of_group(7), 1u);

    EXPECT_TRUE(storage.del_conn(conn));
    EXPECT_TRUE(storage.is_empty());
}
