#include <sstream>
#include "connection_view.hpp"

connection_view_t::connection_view_t(struct connection_view_t::info_v4&& tuple) {
    m_info_v4.m_padding1 = tuple.m_padding1;
    m_info_v4.m_src_addr_v4 = tuple.m_src_addr_v4;
    m_info_v4.m_dst_addr_v4 = tuple.m_dst_addr_v4;
    m_info_v4.m_src_port_v4 = tuple.m_src_port_v4;
    m_info_v4.m_dst_port_v4 = tuple.m_dst_port_v4;

    m_is_filled = true;
}

void connection_view_t::fill(const socket_t::sockaddr_in_t& src_address_info,
                             const socket_t::sockaddr_in_t& dst_address_info) {
    m_ipv = ipv_t::IP_V4;
    m_info_v4.m_dst_addr_v4 = ntohl(dst_address_info.m_sin_addr.s_addr);
    m_info_v4.m_dst_port_v4 = ntohs(dst_address_info.m_sin_port);

    m_info_v4.m_src_addr_v4 = ntohl(src_address_info.m_sin_addr.s_addr);
    m_info_v4.m_src_port_v4 = ntohs(src_address_info.m_sin_port);

    m_is_filled = true;
}

std::string connection_view_t::to_string() const {
    std::stringstream ostr;

    if (m_is_filled == true) {
        ostr << "ipv=" << (int)m_ipv << ";";
        ostr << "src_addr=" << m_info_v4.m_src_addr_v4 << ", src_port=" << m_info_v4.m_src_port_v4 << ";";
        ostr << "dst_addr=" << m_info_v4.m_dst_addr_v4 << ", dst_port=" << m_info_v4.m_dst_port_v4 << ";";
    } else {
        ostr << "connection_view_t object isn't filled yet" << std::endl;
    }

    return ostr.str();
}
