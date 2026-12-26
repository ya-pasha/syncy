#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <fcntl.h>

#include "socket.hpp"

socket_t::socket_t(type_e s_type, bool non_blocking) {
    if (s_type == type_e::UNKNOWN_SOCKET) {
        std::cerr << __PRETTY_FUNCTION__ << ": invalid socket type" << std::endl;
        return;
    }
    m_s_type = s_type;

    if (m_family == SOCKET_ADDR_FAMILY) {
        if (m_proto == SOCKET_UDP_TYPE) {
            m_s_fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (m_s_fd == -1) {
                std::cerr << __PRETTY_FUNCTION__ << ": failed to create UDP socket" << std::endl;
                return;
            }
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": such socket type doesn't support" << std::endl;
            return;
        }
    } else {
        if (m_proto == SOCKET_UDP_TYPE) {
            m_s_fd = socket(AF_INET6, SOCK_DGRAM, 0);
            if (m_s_fd == -1) {
                std::cerr << __PRETTY_FUNCTION__ << ": failed to create UDP socket" << std::endl;
                return;
            }
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": such socket type doesn't support" << std::endl;
            return;
        }
    }

    std::memset(&m_peer_addr, 0, sizeof(m_peer_addr));
    std::memset(&m_addr, 0, sizeof(m_addr));

    m_addr.m_sin_family = (m_family == SOCKET_ADDR_FAMILY ? AF_INET : AF_INET6);
    m_peer_addr.m_sin_family = m_addr.m_sin_family;

    if (s_type == type_e::CLIENT_SOCKET) {
        if (m_family == SOCKET_ADDR_FAMILY) {
            m_peer_addr.m_sin_port = htons(m_server_port);
            m_peer_addr.m_sin_addr.s_addr = htonl(SERVER_PUBLIC_ADDR);
            m_addr.m_sin_addr.s_addr = htonl(INADDR_ANY);
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": invalid IPv6 addr" << std::endl;
            close(m_s_fd);
            m_s_fd = -1;
            return;
        }
    } else {
        m_addr.m_sin_port = htons(m_server_port);
        if (m_family == SOCKET_ADDR_FAMILY) {
            m_addr.m_sin_addr.s_addr = htonl(SERVER_SOCKET_ADDR);
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": invalid IPv6 addr" << std::endl;
            close(m_s_fd);
            m_s_fd = -1;
            return;
        }
    }

    if (bind(m_s_fd, reinterpret_cast<const ::sockaddr*>(&m_addr), sizeof(socket_t::sockaddr_in_t)) == -1) {
        close(m_s_fd);
        m_s_fd = -1;
        return;
    }

    if (non_blocking == true) {
        if (fcntl(m_s_fd, F_SETFL, O_NONBLOCK) < 0) {
            std::cerr << "Failed to fcntl" << std::endl;
            m_s_fd = -1;
            return;
        }
        m_is_blocking = false;
    }

    std::cout << __PRETTY_FUNCTION__
              << ": socket is ready; type = " << (s_type == type_e::CLIENT_SOCKET ? "client" : "server") << std::endl;
}

socket_t::socket_t(socket_t&& other) {
    if (other.m_s_fd != -1) {
        m_s_fd = other.m_s_fd;
        m_s_type = other.m_s_type;
        m_info.m_addr_v6 = other.m_info.m_addr_v6;
        m_info.m_addr_v4 = other.m_info.m_addr_v4;
        std::memcpy(&m_addr, &other.m_addr, sizeof(sockaddr_in_t));
        std::memcpy(&m_peer_addr, &other.m_peer_addr, sizeof(sockaddr_in_t));
        m_server_port = other.m_server_port;
        m_proto = other.m_proto;
        m_family = other.m_family;
        m_is_blocking = other.m_is_blocking;

        other.m_s_fd = -1;
        other.m_s_type = type_e::UNKNOWN_SOCKET;
        other.m_info.m_addr_v6 = 0xFFFFFFFFFFFFFFFF;
        other.m_info.m_addr_v4 = 0xFFFFFFFF;
        std::memset(&other.m_addr, 0, sizeof(sockaddr_in_t));
        std::memset(&other.m_peer_addr, 0, sizeof(sockaddr_in_t));
        other.m_server_port = 0xFFFF;
        other.m_proto = 0xFF;
        other.m_family = 0;
    }
}

socket_t& socket_t::operator=(socket_t&& other) {
    if (this != &other) {
        close_socket();  // release the fd we currently own
        m_s_fd = other.m_s_fd;
        m_s_type = other.m_s_type;
        m_info.m_addr_v6 = other.m_info.m_addr_v6;
        m_info.m_addr_v4 = other.m_info.m_addr_v4;
        std::memcpy(&m_addr, &other.m_addr, sizeof(sockaddr_in_t));
        std::memcpy(&m_peer_addr, &other.m_peer_addr, sizeof(sockaddr_in_t));
        m_server_port = other.m_server_port;
        m_proto = other.m_proto;
        m_family = other.m_family;
        m_is_blocking = other.m_is_blocking;

        // Reset the source, exactly as the move constructor does.
        other.m_s_fd = -1;
        other.m_s_type = type_e::UNKNOWN_SOCKET;
        other.m_info.m_addr_v6 = 0xFFFFFFFFFFFFFFFF;
        other.m_info.m_addr_v4 = 0xFFFFFFFF;
        std::memset(&other.m_addr, 0, sizeof(sockaddr_in_t));
        std::memset(&other.m_peer_addr, 0, sizeof(sockaddr_in_t));
        other.m_server_port = 0xFFFF;
        other.m_proto = 0xFF;
        other.m_family = 0;
    }
    return *this;
}

void socket_t::close_socket() {
    if (m_s_fd != -1) {
        close(m_s_fd);
        m_s_fd = -1;
        std::cout << __PRETTY_FUNCTION__ << ": socket closed successfully" << std::endl;
    }
}

std::string socket_t::to_string() const {
    std::stringstream ostr;

    if (m_s_fd != -1) {
        ostr << "Socket FD!=-1" << std::endl;
    } else {
        ostr << "Socket FD=" << m_s_fd << std::endl;
    }
    ostr << "Socket Type=" << (int)m_s_type << std::endl;

    std::string peer_addr, self_addr;
    char buf[INET_ADDRSTRLEN] = {};

    if (inet_ntop(AF_INET, &m_peer_addr.m_sin_addr, buf, INET_ADDRSTRLEN)) {
        peer_addr = buf;
    } else {
        peer_addr = "inet_ntop() == NULL";
    }

    if (inet_ntop(AF_INET, &m_addr.m_sin_addr, buf, INET_ADDRSTRLEN)) {
        self_addr = buf;
    } else {
        self_addr = "inet_ntop() == NULL";
    }

    if (m_s_type == type_e::SERVER_SOCKET) {
        ostr << "My (server) addr=" << self_addr << "; port=" << (int)m_server_port << std::endl;
        ostr << "Client info=" << peer_addr << std::endl;
    } else {
        ostr << "My (client) addr=" << self_addr << std::endl;
        ostr << "Server info=" << peer_addr << "; port=" << (int)m_server_port << std::endl;
    }

    ostr << "Proto=" << (int)m_proto << std::endl;
    ostr << "Family=" << (int)m_family << std::endl;

    return ostr.str();
}

socket_t::~socket_t() {
    close_socket();
}
