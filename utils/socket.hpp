#pragma once

#include <arpa/inet.h>
// #include <winsock2.h>  // For Windows
// #include <ws2tcpip.h>  // For Windows
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <string>

#include "defines.h"
#include "traits/non_copyable.hpp"

struct socket_t : public non_copyable {
    enum class type_e : uint8_t {
        UNKNOWN_SOCKET = 1 << 0,
        CLIENT_SOCKET = 1 << 1,
        SERVER_SOCKET = 1 << 2,
    };

    socket_t(type_e s_type, bool non_blocking = false);
    socket_t(socket_t&& other);
    socket_t& operator=(socket_t&& other) = default;
    virtual ~socket_t();

    struct sockaddr_t {
        uint16_t m_sa_family;  // Address family (e.g., AF_INET)
        char m_sa_data[14];    // Address data
    };

    // socket for ipv4 family
    struct sockaddr_in_t {
        int16_t m_sin_family;       // Address family (AF_INET)
        uint16_t m_sin_port;        // Port number
        struct in_addr m_sin_addr;  // IP address
        char m_padding1[8];         // Padding to make the structure the same size sockaddr
    };

    bool is_initialized() const { return m_s_fd != -1; }

    const int& get_socket_fd() const { return m_s_fd; }

    sockaddr_in_t& get_peer_addr() { return m_peer_addr; }

    sockaddr_in_t& get_self_addr() { return m_addr; }

    type_e get_socket_type() const { return m_s_type; }

    void close_socket();

    std::string to_string() const;

    bool is_blocking() const { return m_is_blocking; }

    // TODO socket for ipv6 family

private:
    union {
        uint64_t m_addr_v6;

        struct {
            uint32_t m_padding1;
            uint32_t m_addr_v4;
        };
    } m_info;

    int m_s_fd = -1;
    sockaddr_in_t m_addr;
    sockaddr_in_t m_peer_addr;
    uint16_t m_server_port = SOCKET_PORT;
    uint8_t m_proto = SOCKET_PROTO;
    uint8_t m_family = SOCKET_ADDR_FAMILY;
    type_e m_s_type = type_e::UNKNOWN_SOCKET;
    bool m_is_blocking = true;
};
