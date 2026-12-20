#include <iostream>
#include <chrono>
#include <thread>
#include <csignal>
#include <memory>

#include "conversation/request.hpp"
#include "conversation/response.hpp"
#include "client.hpp"

using namespace std::chrono_literals;

bool client_t::is_running = true;

static void sigint_handler(int) {
    client_t::is_running = false;
}

client_t::client_t() {
    m_api = std::make_unique<network_api>(socket_t::type_e::CLIENT_SOCKET);
    if (m_api->is_healthy() == false) {
        throw std::runtime_error("Failed to initialize client's API object");
    }
    signal(SIGINT, sigint_handler);
}

client_t::client_t(std::unique_ptr<base_api> api) {
    m_api = std::move(api);
    if (!m_api) {
        throw std::runtime_error("Failed to initialize client's API");
    }
    if (m_api->is_healthy() == false) {
        throw std::runtime_error("Failed to initialize client's API object by base_api");
    }
    signal(SIGINT, sigint_handler);
}

int client_t::receive(char* storage, connection_view_t& conn_view) {
    int rc = m_api->recv(storage, conn_view);
    return rc;
}

int client_t::send(std::string& mes) {
    int rc = m_api->send(mes);
    return rc;
}

int client_t::send(std::string_view view, connection_view_t* conn_view) {
    int rc = m_api->send_by_view(view, conn_view);
    return rc;
}

int client_t::send_and_receive(std::string_view to_send, char* to_receive, connection_view_t* conn_view) {
    int rc = -1;

    std::cout << __func__ << ": to_send='" << to_send << "';" << std::endl;

    // with block only
    if (send(to_send, conn_view) <= 0) {
        std::cerr << "Failed to send data" << std::endl;
    } else if (receive(to_receive, *conn_view) <= 0) {
        std::cerr << "Failed to receive data" << std::endl;
    } else {
        std::cout << __func__ << ": received='" << to_receive << "';" << std::endl;
        rc = 0;
    }
    return rc;
}

int client_t::passive_cycle() {
    std::cout << __func__ << ": " << client_state_to_str(m_state) << " -> IDLE" << std::endl;
    m_state = state_e::IDLE;
    return 0;
}

int client_t::active_cycle() {
    std::cout << __func__ << ": " << client_state_to_str(m_state) << " -> IDLE" << std::endl;
    m_state = state_e::IDLE;
    return 0;
}

void client_t::update(const client_connection_t& conn, const group_t gid) {
    if (m_connection_storage.update(conn, gid) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to update" << std::endl;
    }
}

bool client_t::insert(const connection_view_t& conn_view, const group_t gid) {
    if (m_connection_storage.add_conn(static_cast<client_connection_t>(conn_view), gid) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to insert: connection already exist" << std::endl;
        return false;
    }
    return true;
}

bool client_t::remove(const client_connection_t& conn) {
    if (m_connection_storage.del_conn(conn) == false) {
        std::cerr << __PRETTY_FUNCTION__ << ": Failed to remove: connection doesn't exist" << std::endl;
        return false;
    }
    return true;
}

const client_connection_t* client_t::get_first_from_group(const group_t gid) {
    const std::set<client_connection_t, connection_t::less_t>* group = m_connection_storage.get_neighbors_by_gid(gid);
    const client_connection_t* rv = nullptr;
    if (group != nullptr && group->size() == 1) {
        rv = std::to_address(group->begin());
    }
    return rv;
}

int client_t::communication_with_server() {
    char recv_message[MESSAGE_MAX_SIZE] = {0};

    request_t hello_server(req_type_e::HELLO_SERVER);
    request_t role_request(req_type_e::ROLE_REQUEST, CLIENT_DEFAULT_GROUP_ID);
    request_t bye_server(req_type_e::FIN_REQUEST);
    size_t idle_counter = 0;

    while (is_running) {
        switch (m_state) {
            case state_e::INITIAL: {
                connection_view_t conn_view;
                if (send(hello_server.payload(), nullptr) <= 0 || receive(recv_message, conn_view) <= 0) {
                    m_prev_state = m_state;
                    m_state = state_e::IDLE;
                    std::cerr << __func__ << ": Failed to send or receive: INITIAL -> IDLE" << std::endl;
                    break;
                }

                response_t server_resp(recv_message, MESSAGE_MAX_SIZE);
                if (server_resp.get_type() == resp_type_e::SERVER_ACK) {
                    if (insert(conn_view, SERVER_CONN_GROUP_ID_VALUE) == false) {
                        std::cerr << __func__ << ": warning: server connection already exists" << std::endl;
                    }
                    m_prev_state = m_state;
                    m_state = state_e::RUNNING;
                    std::cout << __func__ << ": ACK received: INITIAL -> RUNNING" << std::endl;
                } else {
                    m_prev_state = m_state;
                    m_state = state_e::IDLE;
                    std::cerr << __func__ << ": unknown answer received: INITIAL -> IDLE" << std::endl;
                }
                break;
            }
            case state_e::RUNNING: {
                const client_connection_t* conn = get_first_from_group(SERVER_CONN_GROUP_ID_VALUE);
                if (conn == nullptr) {
                    m_prev_state = state_e::INITIAL;
                    m_state = state_e::IDLE;
                    std::cerr << __func__ << ": conn is nullptr: RUNNING -> IDLE -> INITIAL" << std::endl;
                    break;
                }

                connection_view_t conn_view(std::move(conn->get_tuple()));
                switch (conn->m_state) {
                    case client_conn_e::INITIAL:
                        conn->m_state = client_conn_e::ESTABLISHED;
                        [[fallthrough]];
                    case client_conn_e::ESTABLISHED: {
                        m_prev_state = m_state;
                        if (send(role_request.payload(), &conn_view) <= 0 || receive(recv_message, conn_view) <= 0) {
                            m_state = state_e::IDLE;
                            std::cerr << __func__ << ": Failed to send or receive: RUNNING -> IDLE" << std::endl;
                            break;
                        }

                        response_t server_resp(recv_message, MESSAGE_MAX_SIZE);
                        if (server_resp.get_type() == resp_type_e::ROLE_ANSWER) {
                            std::cout << __func__ << ": Received payload is: " << server_resp.payload() << std::endl;

                            m_state = state_e::NOTIFIED;
                            conn->m_state = client_conn_e::NOTIFIED;
                            update(*conn, SERVER_CONN_GROUP_ID_VALUE);

                            std::cout << __func__ << ": RUNNING -> NOTIFIED" << std::endl;
                            // TODO: parse clients from response and save them as connections
                            return 0;
                        } else {
                            m_state = state_e::IDLE;
                            std::cerr << __func__ << ": unknown answer received: RUNNING -> IDLE" << std::endl;
                        }

                        break;
                    }
                    default: {
                        std::cerr << __func__ << ": unknown state handling: conn.m_state=" << (int)conn->m_state
                                  << "; conn.m_prev_state=" << (int)conn->m_prev_state << std::endl;
                        break;
                    }
                }
                break;
            }
            case state_e::IDLE: {
                std::this_thread::sleep_for(1s);
                if (++idle_counter == MAX_IDLE_WAITINGS) {
                    m_prev_state = m_state;
                    m_state = state_e::CLOSING;
                    std::cerr << __func__ << ": Cannot connect to peer after " << MAX_IDLE_WAITINGS << " attempts"
                              << std::endl;
                } else {
                    std::cout << __func__ << ": Restoring after sleep: from 'IDLE' -> '"
                              << client_state_to_str(m_prev_state) << "'" << std::endl;
                    std::swap(m_state, m_prev_state);
                }
                break;
            }
            case state_e::CLOSING: {
                const client_connection_t* conn = get_first_from_group(SERVER_CONN_GROUP_ID_VALUE);
                if (conn == nullptr) {
                    m_prev_state = m_state;
                    m_state = state_e::INVALID;
                    std::cerr << __func__ << ": Invalid connection" << std::endl;
                    break;
                }
                connection_view_t conn_view(std::move(conn->get_tuple()));

                if (send(bye_server.payload(), &conn_view) <= 0 || receive(recv_message, conn_view) <= 0) {
                    idle_counter = 0;
                    m_prev_state = m_state;
                    m_state = state_e::IDLE;
                    std::cerr << __func__ << ": Failed to send or receive: CLOSING -> IDLE" << std::endl;
                } else {
                    if (remove(*conn) == false) {
                        std::cerr << __func__ << ": warning: failed to remove connection" << std::endl;
                    }
                    is_running = false;
                    std::cout << __func__ << ": successfully closed" << std::endl;
                }
                break;
            }
            case state_e::INVALID: {
                std::cerr << __func__ << ": unable to communicate" << std::endl;
                is_running = false;
                break;
            }
            default: {
                std::cerr << __func__ << ": unknown state: " << client_state_to_str(m_state) << std::endl;
                break;
            }
        }
    }
    return 0;
}

std::string client_t::client_state_to_str(state_e state) {
    switch (state) {
        case state_e::INVALID:
            return "INVALID";
        case state_e::IDLE:
            return "IDLE";
        case state_e::INITIAL:
            return "INITIAL";
        case state_e::RUNNING:
            return "RUNNING";
        case state_e::NOTIFIED:
            return "NOTIFIED";
        default:
            return "UNKNOWN";
    }
    return "empty";
}

void client_t::start() {
    size_t idle_counter = 0;

    while (is_running) {
        switch (m_state) {
            case state_e::INITIAL:

            case state_e::RUNNING:
                communication_with_server();
                break;
            case state_e::NOTIFIED:
                std::cerr << "notified state handling here..." << std::endl;
                m_prev_state = m_state;
                m_state = state_e::IDLE;
                break;
            case state_e::IDLE:
                std::this_thread::sleep_for(1s);
                if (++idle_counter == MAX_IDLE_WAITINGS) {
                    m_prev_state = m_state;
                    m_state = state_e::CLOSING;
                    std::cerr << __func__ << ": Cannot connect to peer after " << MAX_IDLE_WAITINGS << " attempts"
                              << std::endl;
                } else {
                    std::cout << __func__ << ": Restoring after sleep: from 'IDLE' -> '"
                              << client_state_to_str(m_prev_state) << "'" << std::endl;
                    std::swap(m_state, m_prev_state);
                }
                break;
            case state_e::CLOSING:
                std::cout << "Client is stopped" << std::endl;
                is_running = false;
                break;
            default:
                break;
        }
    }

    std::cout << "done" << std::endl;
}

client_t::~client_t() {
    if (m_api) {
        m_api.reset();
    }
}
