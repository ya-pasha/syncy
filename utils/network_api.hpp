#pragma once

#include <string_view>
#include <memory>
#include <poll.h>
#include "traits/non_copyable.hpp"

#include "connection_view.hpp"

struct base_api {
    virtual ~base_api() = default;

    virtual int send(std::string&) = 0;
    virtual int send_by_view(std::string_view, const connection_view_t* conn_view = nullptr) = 0;
    virtual int recv(char*, connection_view_t& tmp) = 0;
    virtual bool is_healthy() = 0;
    virtual bool is_non_blocking() const = 0;
};

struct network_api final : public base_api, traits::non_copyable {
    network_api();
    ~network_api() override;
    network_api(const socket_t&) = delete;

    network_api(socket_t&&);
    network_api& operator=(network_api&& other);

    int send(std::string&) override;
    int send_by_view(std::string_view, const connection_view_t* conn_view = nullptr) override;
    int recv(char*, connection_view_t& tmp) override;

    bool is_healthy() override { return (is_socket_valid() && m_success); }

    bool is_non_blocking() const override { return m_is_non_blocking_mode; }

    static int poll_timeout_ms;

private:
    void _send(std::string_view, const connection_view_t* conn_view = nullptr);
    void _recv(char*);

    bool is_socket_valid() { return (m_socket && m_socket->is_initialized()); }

    struct pollfd m_pfd;
    std::unique_ptr<socket_t> m_socket = nullptr;
    int m_bytes = 0;

    socklen_t m_peer_addr_len = 0;
    socklen_t m_self_addr_len = 0;
    socket_t::type_e m_socket_type = socket_t::type_e::UNKNOWN_SOCKET;
    bool m_success = false;
    bool m_is_non_blocking_mode = false;
};
