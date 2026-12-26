#include <gtest/gtest.h>

#include <arpa/inet.h>

#include <type_traits>
#include <utility>

#include "socket.hpp"

// ---------------------------------------------------------------------------
// Type traits
// ---------------------------------------------------------------------------

TEST(SocketTraits, IsMoveOnly) {
    static_assert(std::is_move_constructible_v<socket_t>);
    static_assert(std::is_move_assignable_v<socket_t>);
    static_assert(!std::is_copy_constructible_v<socket_t>);
    static_assert(!std::is_copy_assignable_v<socket_t>);
    static_assert(std::is_destructible_v<socket_t>);
}

// ---------------------------------------------------------------------------
// Invalid construction
// ---------------------------------------------------------------------------

TEST(SocketConstruction, UnknownTypeIsNotInitialized) {
    socket_t s(socket_t::type_e::UNKNOWN_SOCKET);

    EXPECT_FALSE(s.is_initialized());
    EXPECT_EQ(s.get_socket_fd(), -1);
    EXPECT_EQ(s.get_socket_type(), socket_t::type_e::UNKNOWN_SOCKET);
}

// ---------------------------------------------------------------------------
// Getters on valid sockets
// ---------------------------------------------------------------------------

TEST(SocketClient, IsInitializedWithValidFdAndType) {
    socket_t s(socket_t::type_e::CLIENT_SOCKET);

    ASSERT_TRUE(s.is_initialized());
    EXPECT_GE(s.get_socket_fd(), 0);
    EXPECT_EQ(s.get_socket_type(), socket_t::type_e::CLIENT_SOCKET);
    EXPECT_TRUE(s.is_blocking());  // blocking by default
}

TEST(SocketClient, NonBlockingFlag) {
    socket_t s(socket_t::type_e::CLIENT_SOCKET, true);

    ASSERT_TRUE(s.is_initialized());
    EXPECT_FALSE(s.is_blocking());
}

TEST(SocketServer, IsInitializedWithServerType) {
    socket_t s(socket_t::type_e::SERVER_SOCKET);

    ASSERT_TRUE(s.is_initialized());
    EXPECT_GE(s.get_socket_fd(), 0);
    EXPECT_EQ(s.get_socket_type(), socket_t::type_e::SERVER_SOCKET);
    EXPECT_TRUE(s.is_blocking());
}

// ---------------------------------------------------------------------------
// Address fields (checked directly, not via to_string())
// ---------------------------------------------------------------------------

TEST(SocketClient, AddressFields) {
    socket_t s(socket_t::type_e::CLIENT_SOCKET);
    ASSERT_TRUE(s.is_initialized());

    const auto& self = s.get_self_addr();
    const auto& peer = s.get_peer_addr();

    EXPECT_EQ(static_cast<int>(self.m_sin_family), AF_INET);
    EXPECT_EQ(self.m_sin_addr.s_addr, htonl(INADDR_ANY));
    EXPECT_EQ(static_cast<int>(peer.m_sin_family), AF_INET);
    EXPECT_EQ(peer.m_sin_port, htons(SOCKET_PORT));
    EXPECT_EQ(peer.m_sin_addr.s_addr, htonl(SERVER_PUBLIC_ADDR));
}

TEST(SocketServer, AddressFields) {
    socket_t s(socket_t::type_e::SERVER_SOCKET);
    ASSERT_TRUE(s.is_initialized());

    const auto& self = s.get_self_addr();
    const auto& peer = s.get_peer_addr();

    EXPECT_EQ(static_cast<int>(self.m_sin_family), AF_INET);
    EXPECT_EQ(self.m_sin_port, htons(SOCKET_PORT));
    EXPECT_EQ(self.m_sin_addr.s_addr, htonl(SERVER_SOCKET_ADDR));

    // Server keeps the peer address zeroed until a client connects.
    EXPECT_EQ(static_cast<int>(peer.m_sin_family), AF_INET);
    EXPECT_EQ(peer.m_sin_addr.s_addr, 0u);
    EXPECT_EQ(peer.m_sin_port, 0u);
}

// ---------------------------------------------------------------------------
// Move construction
// ---------------------------------------------------------------------------

TEST(SocketMove, MoveConstructorTransfersFd) {
    socket_t src(socket_t::type_e::CLIENT_SOCKET);
    ASSERT_TRUE(src.is_initialized());
    const int original_fd = src.get_socket_fd();

    socket_t dst(std::move(src));

    EXPECT_TRUE(dst.is_initialized());
    EXPECT_EQ(dst.get_socket_fd(), original_fd);
    EXPECT_EQ(dst.get_socket_type(), socket_t::type_e::CLIENT_SOCKET);

    // The source socket is left closed / reset.
    EXPECT_FALSE(src.is_initialized());
    EXPECT_EQ(src.get_socket_fd(), -1);
    EXPECT_EQ(src.get_socket_type(), socket_t::type_e::UNKNOWN_SOCKET);
}

TEST(SocketMove, MovedToSocketClosesCleanly) {
    socket_t src(socket_t::type_e::SERVER_SOCKET);
    ASSERT_TRUE(src.is_initialized());

    socket_t dst(std::move(src));
    ASSERT_TRUE(dst.is_initialized());

    dst.close_socket();
    EXPECT_FALSE(dst.is_initialized());
}

TEST(SocketMove, MoveAssignmentTransfersFdAndResetsSource) {
    socket_t src(socket_t::type_e::CLIENT_SOCKET);
    socket_t dst(socket_t::type_e::CLIENT_SOCKET);
    ASSERT_TRUE(src.is_initialized());
    ASSERT_TRUE(dst.is_initialized());
    const int src_fd = src.get_socket_fd();

    dst = std::move(src);

    EXPECT_TRUE(dst.is_initialized());
    EXPECT_EQ(dst.get_socket_fd(), src_fd);
    EXPECT_EQ(dst.get_socket_type(), socket_t::type_e::CLIENT_SOCKET);

    // Source must be left closed so its destructor won't double-close the fd.
    EXPECT_FALSE(src.is_initialized());
    EXPECT_EQ(src.get_socket_fd(), -1);
    EXPECT_EQ(src.get_socket_type(), socket_t::type_e::UNKNOWN_SOCKET);
}

TEST(SocketMove, MoveAssignmentIsSelfAssignmentSafe) {
    socket_t s(socket_t::type_e::CLIENT_SOCKET);
    ASSERT_TRUE(s.is_initialized());
    const int fd = s.get_socket_fd();

    socket_t* self = &s;
    s = std::move(*self);  // self-move must not close the fd

    EXPECT_TRUE(s.is_initialized());
    EXPECT_EQ(s.get_socket_fd(), fd);
}

// ---------------------------------------------------------------------------
// close_socket
// ---------------------------------------------------------------------------

TEST(SocketClose, IsIdempotent) {
    socket_t s(socket_t::type_e::CLIENT_SOCKET);
    ASSERT_TRUE(s.is_initialized());

    s.close_socket();
    EXPECT_FALSE(s.is_initialized());

    s.close_socket();  // must be a no-op, not a double close / crash
    EXPECT_FALSE(s.is_initialized());
}
