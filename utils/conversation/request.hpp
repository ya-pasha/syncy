#pragma once

#include <string>
#include <string_view>

#include "../defines.h"
#include "traits/movable.hpp"

enum class req_type_e : uint8_t {
    UNKNOWN_REQUEST = 0,
    HELLO_SERVER = 1,
    HELLO_NEIGHBOR = 2,
    ROLE_REQUEST = 3,
    FILE_META_REQUEST = 4,
    DIFF_REQUEST = 5,
    FIN_REQUEST = 6,
    MAX_REQUEST_NUM  // must be last
};

#define GROUP_ID_HEADER "grp_id="

// TODO: test this
struct request_t final : public traits::movable {
    request_t() = delete;
    request_t(const char* raw_data, size_t message_max_size);

    request_t(request_t&& other);
    request_t& operator=(request_t&& other);
    request_t(req_type_e type, uint32_t group_id = 0);

    std::string req_type_to_header(req_type_e type);
    bool is_server_request();

    req_type_e get_type() const { return m_type; }

    size_t get_first_header_size() { return m_first_header_size; }

    std::string_view payload();
    uint32_t parse_group_id() const;

    ~request_t();
    void clear();

private:
    void build_hello_server();
    void build_hello_neighbor();
    void build_role_request(uint32_t group_id);
    void add_group_number(uint32_t group_id);
    void build_file_meta_request();
    void build_diff_request();
    void build_fin_request();

    req_type_e m_type = req_type_e::UNKNOWN_REQUEST;
    std::string m_payload;
    size_t m_first_header_size = 0;
};
