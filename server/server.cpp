#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>
#include <csignal>
#include <cstring>

#include "server.hpp"
#include "conversation/request.hpp"
#include "conversation/response.hpp"

using namespace std::chrono_literals;

bool server_t::is_running = true;

static void sigint_handler(int) {
    server_t::is_running = false;
}

static std::string stringify_set_exclude_conn(
    const std::set<server_connection_t, connection_t::less_t>* server_conns_set, const server_connection_t& conn) {
    std::string res;
    if (server_conns_set == nullptr) {
        return res;
    }

    for (auto it = server_conns_set->begin(); it != server_conns_set->end(); it++) {
        if (it->operator!=(conn)) {
            res.append(it->endpoint());
        }
    }
    return res;
}

void server_t::init_answers_templates() {
    m_sack = new response_t(resp_type_e::SERVER_ACK);
    m_role_answer = new response_t(resp_type_e::ROLE_ANSWER);
    m_sfin_ack = new response_t(resp_type_e::FIN_ACK);
}

server_t::server_t(bool is_non_blocking_mode) {
    m_is_non_blocking_mode = is_non_blocking_mode;
    m_api = std::make_unique<network_api>(socket_t(socket_t::type_e::SERVER_SOCKET, m_is_non_blocking_mode));
    if (m_api->is_healthy() == false) {
        throw std::runtime_error("Failed to initialize server's API object");
    }
    if (m_is_non_blocking_mode != m_api->is_non_blocking()) {
        throw std::runtime_error("Failed to initialize server's socket with non-blocking mode");
    }
    signal(SIGINT, sigint_handler);
    init_answers_templates();
}

server_t::server_t(std::unique_ptr<base_api> api) {
    m_api = std::move(api);
    if (!m_api) {
        throw std::runtime_error("Failed to initialize server's API");
    }
    if (m_api->is_healthy() == false) {
        throw std::runtime_error("Failed to initialize server's API object by base_api");
    }
    signal(SIGINT, sigint_handler);
    init_answers_templates();
}

bool server_t::insert(const connection_view_t& conn_view, const group_t gid) {
    if (m_connection_storage.add_conn(static_cast<server_connection_t>(conn_view), gid) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to insert: connection already exist" << std::endl;
        return false;
    }
    return true;
}

bool server_t::remove(const server_connection_t& conn) {
    if (m_connection_storage.del_conn(conn) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to remove: connection doesn't exist" << std::endl;
        return false;
    }
    return true;
}

conn_member_it_and_existence<server_connection_t> server_t::find(const connection_view_t& conn_view) {
    return m_connection_storage.find(conn_view);
}

void server_t::update(const server_connection_t& conn, const group_t gid) {
    if (m_connection_storage.update(conn, gid) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to update" << std::endl;
    }
}

conn_member_it_and_existence<server_connection_t> server_t::save_or_get(const connection_view_t& conn_view) {
    conn_member_it_and_existence<server_connection_t> find_res = find(conn_view);
    conn_member_iterator<server_connection_t> it = find_res.first;
    bool rv = true;

    if (find_res.second == false) {
        std::cout << __func__ << ": new connection: " << conn_view.to_string() << std::endl;
        if (insert(conn_view, PENDING_GROUP_ID_VALUE) == true) {
            find_res = find(conn_view);
            if (find_res.second == false) {
                std::cerr << __PRETTY_FUNCTION__ << ": Failed to find connection after insert" << std::endl;
                rv = false;
            }
            it = find_res.first;
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to insert new conn with PENDING_GROUP_ID_VALUE" << std::endl;
            rv = false;
        }
    } else {
        std::cout << __func__ << ": connection exists: " << conn_view.to_string() << std::endl;
    }

    return std::make_pair(it, rv);
}

std::string_view server_t::process_conn(const request_t& req, connection_view_t view) {
    response_t* tmp_response = nullptr;
    uint32_t requested_group_id = 0;

    if (view.is_filled() == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": invalid connection" << std::endl;
        return {};
    }

    auto conn_info = save_or_get(view);
    if (conn_info.second == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to find or save" << std::endl;
        return {};
    }
    auto& conn = conn_info.first->first;
    if (conn.m_state == server_conn_e::IDLE) {
        conn.m_state = conn.m_prev_state;
        conn.m_prev_state = server_conn_e::IDLE;
    }

    group_t current_gid = conn_info.first->second;
    std::string neighbors_info;

    req_type_e request_type = req.get_type();
    switch (request_type) {
        case req_type_e::HELLO_SERVER:
            if (conn.m_state != server_conn_e::LISTENING) {
                break;
            }

            conn.m_prev_state = conn.m_state;
            conn.m_state = server_conn_e::ESTABLISHED;
            update(conn, current_gid);

            tmp_response = m_sack;
            break;
        case req_type_e::ROLE_REQUEST:
            if (conn.m_state != server_conn_e::ESTABLISHED) {
                break;
            }
            conn.m_prev_state = conn.m_state;

            requested_group_id = req.parse_group_id();
            if (requested_group_id == INVALID_GROUP_ID_VALUE) {
                std::cerr << "Request with invalid group id value have received" << std::endl;
                // send error and try again
                conn.m_state = server_conn_e::IDLE;
                update(conn, current_gid);
                break;
            }

            if (m_connection_storage.get_size_of_group(requested_group_id) == 0) {
                conn.m_must_be_active = true;
            }

            neighbors_info =
                stringify_set_exclude_conn(m_connection_storage.get_neighbors_by_gid(requested_group_id), conn);
            if (neighbors_info.size()) {
                m_role_answer->append_to_payload(neighbors_info);
            } else {
                conn.m_state = server_conn_e::IDLE;
                update(conn, requested_group_id);
                break;
            }

            conn.m_state = server_conn_e::ESTABLISHED;
            update(conn, requested_group_id);
            tmp_response = m_role_answer;
            break;
        case req_type_e::FIN_REQUEST:
            conn.m_prev_state = conn.m_state;
            conn.m_state = server_conn_e::CLOSED;
            remove(conn);

            tmp_response = m_sfin_ack;
            break;
        default:
            assert(0);
            break;
    }

    std::string_view answer = tmp_response != nullptr ? tmp_response->payload() : "";
    return answer;
}

int server_t::receive(char* storage, connection_view_t& tmp_conn) {
    int rc = m_api->recv(storage, tmp_conn);
    if (rc < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to receive" << std::endl;
    }
    return rc;
}

int server_t::send(std::string& mes) {
    int rc = m_api->send(mes);
    return rc;
}

int server_t::send(std::string_view payload_view, const connection_view_t* conn_view) {
    int rc = m_api->send_by_view(payload_view, conn_view);
    return rc;
}

void server_t::start() {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    int idle_counter = 0, recv_bytes = 0, send_bytes = 0;

    m_state = state_e::RUNNING;

    std::cout << "Server is running" << std::endl;

    while (is_running) {
        connection_view_t conn_view;

        if (m_state == state_e::IDLE) {
            std::this_thread::sleep_for(2ms);
            m_state = state_e::RUNNING;
        }

        recv_bytes = receive(recv_message, conn_view);
        if (recv_bytes <= 0) {
            m_state = server_t::state_e::IDLE;
            continue;
        }

        request_t received_request(recv_message, MESSAGE_MAX_SIZE);
        if (!received_request.is_server_request()) {
            std::cerr << __PRETTY_FUNCTION__ << ": this request type is not for me" << std::endl;
            m_state = server_t::state_e::IDLE;
            continue;
        }

        std::string_view answer = process_conn(received_request, conn_view);
        // TODO: send answer only if it isn't an empty (client must be non-blocking on read for it)

        send_bytes = send(answer, &conn_view);
        if (send_bytes < 0) {
            if (idle_counter++ < MAX_IDLE_WAITINGS) {
                m_state = state_e::IDLE;
                std::cerr << __PRETTY_FUNCTION__ << ": Failed to send, attempt #" << idle_counter << std::endl;
            } else {
                std::cerr << __PRETTY_FUNCTION__ << ": Failed to send after " << MAX_IDLE_WAITINGS << " attempts !!!"
                          << std::endl;
            }
        } else {
            std::cout << __PRETTY_FUNCTION__ << ": '" << answer << "' sended successfully\n" << std::endl;
            idle_counter = 0;
        }
        if (m_role_answer->reset_extra_payload() == false) {
            std::cerr << __PRETTY_FUNCTION__ << ": Failed to reset extra payload of role answer" << std::endl;
        }
        std::memset(recv_message, 0, recv_bytes);
    }

    std::cout << "Server is stopped" << std::endl;
}

server_t::~server_t() {
    if (m_api) {
        m_api.reset();
    }
    if (m_sfin_ack) {
        delete m_sfin_ack;
        m_sfin_ack = nullptr;
    }
    if (m_role_answer) {
        delete m_role_answer;
        m_role_answer = nullptr;
    }
    if (m_sack) {
        delete m_sack;
        m_sack = nullptr;
    }
}
