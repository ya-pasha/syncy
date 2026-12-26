#pragma once

#include "network_api.hpp"
#include "connection_storage.hpp"
#include "traits/non_copyable.hpp"
// TODO: I should realize three methods. First method will send HELLO_SERVER and ROLE_REQUEST to server.
// Depends on value of ROLE_ANSWER we will call second or third methods that corresponds role's behavor.
// Second and third methods are nested FSMs in external FSM

class client_t : public traits::non_copyable {
    connection_storage_t<client_connection_t>& m_connection_storage = connection_storage_t<client_connection_t>::get();

    std::unique_ptr<base_api> m_api = nullptr;

    bool is_active = false;

    int send_and_receive(std::string_view to_send, char* to_receive, connection_view_t* view = nullptr);

    int passive_cycle();
    int active_cycle();

    void update(const client_connection_t& conn, const group_t gid);
    bool insert(const connection_view_t& conn_view, const group_t gid);
    bool remove(const client_connection_t& conn);
    const client_connection_t* get_first_from_group(const group_t gid);

    int communication_with_server();

    enum class state_e : uint8_t {
        INVALID = 0,
        IDLE,
        INITIAL,
        RUNNING,
        NOTIFIED,
        CLOSING,
    };

    std::string client_state_to_str(state_e state);

    state_e m_state = state_e::INITIAL;
    state_e m_prev_state = state_e::IDLE;

public:
    client_t();
    client_t(std::unique_ptr<base_api> api);  // for test purposes
    ~client_t();

    bool is_healthy() { return (m_api && m_api->is_healthy()); }

    int receive(char* storage, connection_view_t& conn_view);
    int send(std::string& mes);
    int send(std::string_view view, connection_view_t* conn_view = nullptr);

    void start();

    static bool is_running;
};
