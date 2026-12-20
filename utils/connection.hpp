#pragma once
#include <iostream>

#include "connection_view.hpp"

/**
 * Object of this class stores full information about UDP connection.
 * Filled by connection_view_t. Values are stored in host-byte order
 */
struct connection_t {
    union {
        struct {
            uint64_t m_src_addr_v6;
            uint64_t m_dst_addr_v6;
            uint16_t m_src_port_v6;
            uint16_t m_dst_port_v6;
        };

        struct {
            uint64_t m_padding1;
            uint32_t m_src_addr_v4;
            uint32_t m_dst_addr_v4;
            uint16_t m_src_port_v4;
            uint16_t m_dst_port_v4;
        };
    };

    ipv_t m_ipv = ipv_t::IP_V4;
    // doesn't participate in sorting process of std::map
    mutable bool m_must_be_active = false;

    struct less_t {
        using is_transparent = void;

        bool operator()(const connection_t& a, const connection_t& b) const;
        bool operator()(const connection_t& a, const connection_view_t& b) const;
        bool operator()(const connection_view_t& a, const connection_t& b) const;
    };

    connection_t() = default;
    connection_t(const connection_view_t&);
    virtual ~connection_t() = default;

    virtual std::string to_string() const;
    virtual connection_view_t::info_v4 get_tuple() const;

    virtual bool operator==(const connection_t& b) const;
    virtual bool operator!=(const connection_t& b) const;
};

enum class server_conn_e : uint8_t {
    INITIAL = 0,
    LISTENING = 1 << 0,
    ESTABLISHED = 1 << 1,
    IDLE = 1 << 2,
    CLOSED = 1 << 3,
};

struct server_connection_t final : public connection_t {
    server_connection_t() : connection_t() { m_state = server_conn_e::LISTENING; }

    server_connection_t(const connection_view_t& view) : connection_t(view) { m_state = server_conn_e::LISTENING; }

    // they don't participate in sorting process of std::map
    mutable server_conn_e m_prev_state = server_conn_e::INITIAL;
    mutable server_conn_e m_state = server_conn_e::INITIAL;

    std::string to_string() const override;
    std::string endpoint() const;
};

enum class client_conn_e : uint8_t {
    INITIAL = 0,
    ESTABLISHED = 1,
    NOTIFIED = 2,
    IDLE = 3,
    EXPLORATION = 4,  // for active client only
    LISTENING = 5,    // for passive client only
    ACTIVE = 6,       // for active client only
    PASSIVE = 7,      // for passive client only
    CLOSING = 8,
    MAX_STATE_NUM
};

struct client_connection_t final : public connection_t {
    client_connection_t() : connection_t() { std::cout << __PRETTY_FUNCTION__ << std::endl; }

    client_connection_t(const connection_view_t& view) : connection_t(view) {
        std::cout << __PRETTY_FUNCTION__ << std::endl;
    }

    // they don't participate in sorting process of std::map
    mutable client_conn_e m_prev_state = client_conn_e::INITIAL;
    mutable client_conn_e m_state = client_conn_e::INITIAL;

    std::string to_string() const override;
};
