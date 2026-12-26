#pragma once

#include <string>
#include <string_view>

#include "../defines.h"
#include "traits/movable.hpp"

enum class resp_type_e : uint8_t {
    UNKNOWN_ANSWER = 0,
    SERVER_ACK = 1,
    CLIENT_ACK = 2,
    ROLE_ANSWER = 3,
    FILE_META_ANSWER = 4,
    DIFF_ANSWER = 5,
    FIN_ACK = 6,
    MAX_RESPONSE_NUM  // must be last
};

// TODO: test this
struct response_t final : public traits::movable {
    response_t() = delete;

    response_t(response_t&& other);
    response_t& operator=(response_t&& other);
    response_t(resp_type_e type);
    response_t(const char* raw_data, size_t message_max_size);

    std::string resp_type_to_header(resp_type_e type);

    resp_type_e get_type() { return m_type; }

    void append_to_payload(const std::string& extra_info);
    bool reset_extra_payload();
    std::string_view payload();
    uint32_t get_extra_payload_idx();

    ~response_t();
    void clear();

private:
    // answer on server hello
    void build_server_ack();
    // answer on neighbor hello
    void build_client_ack();
    void build_role_answr();
    void build_file_meta_answr();
    void build_diff_answr();
    void build_fin_ack();

    resp_type_e m_type = resp_type_e::UNKNOWN_ANSWER;
    std::string m_payload;
    uint32_t m_extra_payloads_start_idx = 0;
};
