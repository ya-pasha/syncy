#include <iostream>
#include <cstring>
#include <cassert>

#include "network_api.hpp"

int network_api::poll_timeout_ms = 5;

network_api::network_api() {}

network_api::network_api(socket_t&& socket) {
    m_socket = std::make_unique<socket_t>(std::move(socket));
    if (!m_socket) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to create socket by moving operation" << std::endl;
        return;
    }
    if (!m_socket->is_initialized()) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to initialize a socket" << std::endl;
        return;
    }

    switch (m_socket->get_socket_type()) {
        case socket_t::type_e::CLIENT_SOCKET:
        case socket_t::type_e::SERVER_SOCKET:
            m_peer_addr_len = sizeof(m_socket->get_peer_addr());
            m_self_addr_len = sizeof(m_socket->get_self_addr());
            break;
        case socket_t::type_e::UNKNOWN_SOCKET:
        default:
            std::cerr << __PRETTY_FUNCTION__ << ": invalid socket type" << std::endl;
            return;
    }
    m_socket_type = m_socket->get_socket_type();
    if (m_socket->is_blocking() == false) {
        m_pfd.fd = m_socket->get_socket_fd();
        m_pfd.events = (POLLIN | POLLOUT);
        m_is_non_blocking_mode = true;
    }
    m_success = true;
}

network_api& network_api::operator=(network_api&& other) {
    if (!other.m_socket) {
        std::cerr << __PRETTY_FUNCTION__ << ": Invalid socket from 'other' object" << std::endl;
        return other;
    }
    m_success = false;

    m_socket.reset(other.m_socket.release());
    if (!m_socket) {
        std::cerr << __PRETTY_FUNCTION__ << ": invalid socket pointer after reset" << std::endl;
        return *this;
    }
    if (!m_socket->is_initialized()) {
        std::cerr << __PRETTY_FUNCTION__ << ": socket is not initialized" << std::endl;
        return *this;
    }

    switch (m_socket->get_socket_type()) {
        case socket_t::type_e::CLIENT_SOCKET:
        case socket_t::type_e::SERVER_SOCKET:
            m_peer_addr_len = other.m_peer_addr_len;
            m_self_addr_len = other.m_self_addr_len;
            break;
        case socket_t::type_e::UNKNOWN_SOCKET:
        default:
            std::cerr << __PRETTY_FUNCTION__ << ": invalid socket type" << std::endl;
            return *this;
    }
    m_socket_type = other.m_socket_type;
    m_is_non_blocking_mode = other.m_is_non_blocking_mode;
    if (m_is_non_blocking_mode == true) {
        std::memcpy(&m_pfd, &other.m_pfd, sizeof(struct pollfd));
    }
    m_success = true;
    return *this;
}

void network_api::_send(std::string_view view, const connection_view_t* conn_view) {
    if (conn_view != nullptr) {
        socket_t::sockaddr_in_t endpoint_info;
        std::memset(&endpoint_info, 0, sizeof(socket_t::sockaddr_in_t));
        if (conn_view->m_ipv == ipv_t::IP_V4) {
            endpoint_info.m_sin_family = AF_INET;
            endpoint_info.m_sin_port = htons(conn_view->m_info_v4.m_dst_port_v4);
            endpoint_info.m_sin_addr.s_addr = htonl(conn_view->m_info_v4.m_dst_addr_v4);
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": unsupported IP version" << std::endl;
        }
        m_bytes = sendto(m_socket->get_socket_fd(), view.data(), view.size(), 0, (struct ::sockaddr*)&endpoint_info,
                         m_peer_addr_len);
    } else {
        m_bytes = sendto(m_socket->get_socket_fd(), view.data(), view.size(), 0,
                         (struct ::sockaddr*)&m_socket->get_peer_addr(), m_peer_addr_len);
    }
}

int network_api::send(std::string& mes) {
    std::string_view view(mes);
    _send(view);

    if (m_bytes < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; m_bytes = " << m_bytes << std::endl;
    }
    return m_bytes;
}

int network_api::send_by_view(std::string_view view, const connection_view_t* conn_view) {
    m_bytes = 0;
    if (m_is_non_blocking_mode == true) {
        if (poll(&m_pfd, 1, poll_timeout_ms) > 0) {
            if (m_pfd.revents & POLLOUT) {
                _send(view, conn_view);
                if (m_bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                    return -1;
                }
            }
        }
    } else {
        _send(view, conn_view);
    }
    return m_bytes;
}

void network_api::_recv(char* storage) {
    m_bytes = recvfrom(m_socket->get_socket_fd(), storage, MESSAGE_MAX_SIZE - 1, 0,
                       (struct ::sockaddr*)&m_socket->get_peer_addr(), &m_peer_addr_len);
    // std::cout << __func__ << ": bytes=" << m_bytes << "; what='" << storage << "';" << std::endl;
}

int network_api::recv(char* storage, connection_view_t& connection_view) {
    m_bytes = 0;
    if (m_is_non_blocking_mode == true) {
        if (poll(&m_pfd, 1, poll_timeout_ms) > 0) {
            if (m_pfd.revents & POLLIN) {
                _recv(storage);
                if (m_bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                    return -1;
                } else if (m_bytes > 0 && connection_view.is_filled() == false) {
                    connection_view.fill(m_socket->get_self_addr(), m_socket->get_peer_addr());
                }
            }
        }
    } else {
        _recv(storage);
        if (m_bytes > 0 && connection_view.is_filled() == false) {
            connection_view.fill(m_socket->get_self_addr(), m_socket->get_peer_addr());
        }
    }
    if (m_bytes > 0) {
        storage[m_bytes] = 0;
    }
    return m_bytes;
}

network_api::~network_api() {
    std::cout << __PRETTY_FUNCTION__ << std::endl;
    m_success = false;
    m_socket_type = socket_t::type_e::UNKNOWN_SOCKET;
    m_peer_addr_len = 0;
    m_self_addr_len = 0;
    if (m_socket) {
        m_socket.reset();
    }
}
