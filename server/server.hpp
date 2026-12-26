#pragma once

#include "network_api.hpp"
#include "connection_storage.hpp"

struct request_t;
struct response_t;

// TODO: method "start" or method "run", that will realize his automata
class server_t : public traits::non_copyable {
    // TODO: need to test this
    connection_storage_t<server_connection_t>& m_connection_storage = connection_storage_t<server_connection_t>::get();

    std::unique_ptr<base_api> m_api = nullptr;
    bool m_is_non_blocking_mode = false;

    bool insert(const connection_view_t&, const group_t);
    bool remove(const server_connection_t&);
    bool check(const connection_view_t&);
    conn_member_it_and_existence<server_connection_t> find(const connection_view_t&);
    void update(const server_connection_t& conn, const group_t gid);
    conn_member_it_and_existence<server_connection_t> save_or_get(const connection_view_t& conn_view);
    std::string_view process_conn(const request_t& req, connection_view_t view);

    response_t* m_sack = nullptr;
    response_t* m_role_answer = nullptr;
    response_t* m_sfin_ack = nullptr;

    enum class state_e : uint8_t {
        IDLE = 0,
        RUNNING,
    };

public:
    server_t(bool is_non_blocking_mode = true);
    server_t(std::unique_ptr<base_api> api);  // for test purposes
    server_t(const server_t& other) = delete;
    server_t(server_t&& other) = delete;
    ~server_t();

    server_t& operator=(const server_t& other) = delete;
    server_t& operator=(server_t&& other) = delete;
    void init_answers_templates();

    bool is_healthy() { return (m_api && m_api->is_healthy()); }

    int receive(char* storage, connection_view_t& tmp_conn);
    int send(std::string& mes);  // for live test purpose
    int send(std::string_view payload_view, const connection_view_t* conn_view = nullptr);

    void start();

    state_e m_state = state_e::IDLE;
    static bool is_running;
};
