#include "connection.hpp"

#include <sstream>
#include <iostream>

connection_t::connection_t(const connection_view_t& view) {
    m_src_addr_v6 = view.m_info_v6.m_src_addr_v6;
    m_dst_addr_v6 = view.m_info_v6.m_dst_addr_v6;
    m_src_port_v6 = view.m_info_v6.m_src_port_v6;
    m_dst_port_v6 = view.m_info_v6.m_dst_port_v6;

    m_src_addr_v4 = view.m_info_v4.m_src_addr_v4;
    m_dst_addr_v4 = view.m_info_v4.m_dst_addr_v4;
    m_src_port_v4 = view.m_info_v4.m_src_port_v4;
    m_dst_port_v4 = view.m_info_v4.m_dst_port_v4;

    m_ipv = view.m_ipv;
}

bool connection_t::less_t::operator()(const connection_t& a, const connection_t& b) const {
    if (a.m_ipv != b.m_ipv)
        return a.m_ipv < b.m_ipv;
    switch (a.m_ipv) {
        case ipv_t::IP_V4: {
            if (a.m_src_addr_v4 != b.m_src_addr_v4)
                return a.m_src_addr_v4 < b.m_src_addr_v4;
            if (a.m_dst_addr_v4 != b.m_dst_addr_v4)
                return a.m_dst_addr_v4 < b.m_dst_addr_v4;
            if (a.m_src_port_v4 != b.m_src_port_v4)
                return a.m_src_port_v4 < b.m_src_port_v4;
            if (a.m_dst_port_v4 != b.m_dst_port_v4)
                return a.m_dst_port_v4 < b.m_dst_port_v4;
            break;
        }
        case ipv_t::IP_V6: {
            if (a.m_src_addr_v6 != b.m_src_addr_v6)
                return a.m_src_addr_v6 < b.m_src_addr_v6;
            if (a.m_dst_addr_v6 != b.m_dst_addr_v6)
                return a.m_dst_addr_v6 < b.m_dst_addr_v6;
            if (a.m_src_port_v6 != b.m_src_port_v6)
                return a.m_src_port_v6 < b.m_src_port_v6;
            if (a.m_dst_port_v6 != b.m_dst_port_v6)
                return a.m_dst_port_v6 < b.m_dst_port_v6;
            break;
        }
        default: {
            std::cerr << "Invalid connection's IP version\n";
            break;
        }
    }

    return false;
}

bool connection_t::less_t::operator()(const connection_t& a, const connection_view_t& b) const {
    if (b.is_filled() == false)
        return false;
    if (a.m_ipv != b.m_ipv)
        return a.m_ipv < b.m_ipv;
    switch (a.m_ipv) {
        case ipv_t::IP_V4: {
            if (a.m_src_addr_v4 != b.m_info_v4.m_src_addr_v4)
                return a.m_src_addr_v4 < b.m_info_v4.m_src_addr_v4;
            if (a.m_dst_addr_v4 != b.m_info_v4.m_dst_addr_v4)
                return a.m_dst_addr_v4 < b.m_info_v4.m_dst_addr_v4;
            if (a.m_src_port_v4 != b.m_info_v4.m_src_port_v4)
                return a.m_src_port_v4 < b.m_info_v4.m_src_port_v4;
            if (a.m_dst_port_v4 != b.m_info_v4.m_dst_port_v4)
                return a.m_dst_port_v4 < b.m_info_v4.m_dst_port_v4;
            break;
        }
        case ipv_t::IP_V6: {
            if (a.m_src_addr_v6 != b.m_info_v6.m_src_addr_v6)
                return a.m_src_addr_v6 < b.m_info_v6.m_src_addr_v6;
            if (a.m_dst_addr_v6 != b.m_info_v6.m_dst_addr_v6)
                return a.m_dst_addr_v6 < b.m_info_v6.m_dst_addr_v6;
            if (a.m_src_port_v6 != b.m_info_v6.m_src_port_v6)
                return a.m_src_port_v6 < b.m_info_v6.m_src_port_v6;
            if (a.m_dst_port_v6 != b.m_info_v6.m_dst_port_v6)
                return a.m_dst_port_v6 < b.m_info_v6.m_dst_port_v6;
            break;
        }
        default: {
            std::cerr << "Invalid connection's IP version\n";
            break;
        }
    }

    return false;
}

bool connection_t::less_t::operator()(const connection_view_t& a, const connection_t& b) const {
    if (a.is_filled() == false)
        return true;
    if (a.m_ipv != b.m_ipv)
        return a.m_ipv < b.m_ipv;
    switch (a.m_ipv) {
        case ipv_t::IP_V4: {
            if (a.m_info_v4.m_src_addr_v4 != b.m_src_addr_v4)
                return a.m_info_v4.m_src_addr_v4 < b.m_src_addr_v4;
            if (a.m_info_v4.m_dst_addr_v4 != b.m_dst_addr_v4)
                return a.m_info_v4.m_dst_addr_v4 < b.m_dst_addr_v4;
            if (a.m_info_v4.m_src_port_v4 != b.m_src_port_v4)
                return a.m_info_v4.m_src_port_v4 < b.m_src_port_v4;
            if (a.m_info_v4.m_dst_port_v4 != b.m_dst_port_v4)
                return a.m_info_v4.m_dst_port_v4 < b.m_dst_port_v4;
            break;
        }
        case ipv_t::IP_V6: {
            if (a.m_info_v6.m_src_addr_v6 != b.m_src_addr_v6)
                return a.m_info_v6.m_src_addr_v6 < b.m_src_addr_v6;
            if (a.m_info_v6.m_dst_addr_v6 != b.m_dst_addr_v6)
                return a.m_info_v6.m_dst_addr_v6 < b.m_dst_addr_v6;
            if (a.m_info_v6.m_src_port_v6 != b.m_src_port_v6)
                return a.m_info_v6.m_src_port_v6 < b.m_src_port_v6;
            if (a.m_info_v6.m_dst_port_v6 != b.m_dst_port_v6)
                return a.m_info_v6.m_dst_port_v6 < b.m_dst_port_v6;
            break;
        }
        default: {
            std::cerr << "Invalid connection's IP version\n";
            break;
        }
    }

    return false;
}

connection_view_t::info_v4 connection_t::get_tuple() const {
    connection_view_t::info_v4 info;
    info.m_padding1 = m_padding1;
    info.m_src_addr_v4 = m_src_addr_v4;
    info.m_dst_addr_v4 = m_dst_addr_v4;
    info.m_src_port_v4 = m_src_port_v4;
    info.m_dst_port_v4 = m_dst_port_v4;

    return info;
}

std::string connection_t::to_string() const {
    std::stringstream ostr;

    ostr << "ipv=" << (int)m_ipv << ";src_addr=" << m_src_addr_v4 << ";src_port=" << m_src_port_v4
         << ";dst_addr=" << m_dst_addr_v4 << ";dst_port=" << m_dst_port_v4 << ";";

    return ostr.str();
}

bool connection_t::operator==(const connection_t& b) const {
    if (m_ipv != b.m_ipv)
        return false;
    switch (m_ipv) {
        case ipv_t::IP_V4: {
            if (m_src_addr_v4 != b.m_src_addr_v4 || m_dst_addr_v4 != b.m_dst_addr_v4 ||
                m_src_port_v4 != b.m_src_port_v4 || m_dst_port_v4 != b.m_dst_port_v4) {
                return false;
            }
            break;
        }
        case ipv_t::IP_V6: {
            if (m_src_addr_v6 != b.m_src_addr_v6 || m_dst_addr_v6 != b.m_dst_addr_v6 ||
                m_src_port_v6 != b.m_src_port_v6 || m_dst_port_v6 != b.m_dst_port_v6) {
                return false;
            }
            break;
        }
        default: {
            std::cerr << "Invalid connection's IP version\n";
            break;
        }
    }
    return true;
}

bool connection_t::operator!=(const connection_t& b) const {
    return !(*this == b);
}

static std::string server_conn_state_to_str(const server_conn_e state) {
    switch (state) {
        case server_conn_e::INITIAL:
            return "INITIAL";
        case server_conn_e::LISTENING:
            return "LISTENING";
        case server_conn_e::ESTABLISHED:
            return "ESTABLISHED";
        case server_conn_e::IDLE:
            return "IDLE";
        case server_conn_e::CLOSED:
            return "CLOSED";
        default:
            return "UNKNOWN";
    }
}

std::string server_connection_t::to_string() const {
    std::string out = connection_t::to_string();
    std::stringstream ostr;

    ostr << "s_state=" << server_conn_state_to_str(m_state)
         << ";s_prev_state=" << server_conn_state_to_str(m_prev_state) << ";";
    out.append(ostr.str());

    return out;
}

std::string server_connection_t::endpoint() const {
    std::stringstream ostr;
    ostr << "conn={mode=" << m_must_be_active << ";ep={v=" << (int)m_ipv << ";addr=" << m_dst_addr_v4
         << ";port=" << m_dst_port_v4 << "}};";
    return ostr.str();
}

static std::string client_conn_state_to_str(const client_conn_e state) {
    switch (state) {
        case client_conn_e::INITIAL:
            return "INITIAL";
        case client_conn_e::ESTABLISHED:
            return "ESTABLISHED";
        case client_conn_e::NOTIFIED:
            return "NOTIFIED";
        case client_conn_e::IDLE:
            return "IDLE";
        case client_conn_e::EXPLORATION:
            return "EXPLORATION";
        case client_conn_e::LISTENING:
            return "LISTENING";
        case client_conn_e::ACTIVE:
            return "ACTIVE";
        case client_conn_e::PASSIVE:
            return "PASSIVE";
        case client_conn_e::CLOSING:
            return "CLOSING";
        default:
            return "UNKNOWN";
    }
}

std::string client_connection_t::to_string() const {
    std::string out = connection_t::to_string();
    std::stringstream ostr;

    ostr << "c_state=" << client_conn_state_to_str(m_state)
         << ";c_prev_state=" << client_conn_state_to_str(m_prev_state) << ";";
    out.append(ostr.str());

    return out;
}
