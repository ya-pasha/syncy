#pragma once

#include "socket.hpp"

enum class ipv_t {
    IP_V4 = 0,
    IP_V6,
};

/**
 * Object of this class stores minimal info about UDP conenction
 * Filled in network_api's methods. Values are stored in host-byte order.
 *
 * Relation - one view to one connection
 */
struct connection_view_t {
    struct info_v6 {
        uint64_t m_src_addr_v6;
        uint64_t m_dst_addr_v6;
        uint16_t m_src_port_v6;
        uint16_t m_dst_port_v6;
    };

    struct info_v4 {
        uint64_t m_padding1;
        uint32_t m_src_addr_v4;
        uint32_t m_dst_addr_v4;
        uint16_t m_src_port_v4;
        uint16_t m_dst_port_v4;
    };

    union {
        info_v6 m_info_v6;
        info_v4 m_info_v4;
    };

    ipv_t m_ipv = ipv_t::IP_V4;
    connection_view_t() = default;
    connection_view_t(struct info_v4&& tuple);
    connection_view_t(const struct info_v4& tuple) = delete;
    void fill(const socket_t::sockaddr_in_t& src_address_info, const socket_t::sockaddr_in_t& dst_address_info);

    bool is_filled() const { return m_is_filled; }

    std::string to_string() const;

private:
    bool m_is_filled = false;
};
