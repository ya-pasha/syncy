#include <iostream>
#include <cstring>
#include <charconv>

#include "request.hpp"

request_t::request_t(request_t&& other) {
    m_payload = other.m_payload;
    m_type = other.m_type;
    m_first_header_size = other.m_first_header_size;

    other.clear();
}

request_t& request_t::operator=(request_t&& other) {
    m_payload = other.m_payload;
    m_type = other.m_type;
    m_first_header_size = other.m_first_header_size;

    other.clear();
    return *this;
}

request_t::request_t(req_type_e type, uint32_t group_id) {
    if (type == req_type_e::UNKNOWN_REQUEST) {
        throw std::runtime_error("Invalid request type");
    }
    m_type = type;
    switch (m_type) {
        case req_type_e::HELLO_SERVER:
            std::cout << __PRETTY_FUNCTION__ << "Hello request" << std::endl;
            build_hello_server();
            break;
        case req_type_e::HELLO_NEIGHBOR:
            std::cout << __PRETTY_FUNCTION__ << "Hello neighbor" << std::endl;
            build_hello_neighbor();
            break;
        case req_type_e::ROLE_REQUEST:
            std::cout << __PRETTY_FUNCTION__ << "Role request" << std::endl;
            build_role_request(group_id);
            break;
        case req_type_e::FILE_META_REQUEST:
            std::cout << __PRETTY_FUNCTION__ << "File meta request" << std::endl;
            build_file_meta_request();
            break;
        case req_type_e::DIFF_REQUEST:
            std::cout << __PRETTY_FUNCTION__ << "Diff request" << std::endl;
            build_diff_request();
            break;
        case req_type_e::FIN_REQUEST:
            std::cout << __PRETTY_FUNCTION__ << "Fin request" << std::endl;
            build_fin_request();
            break;
        default:
            throw std::runtime_error("Invalid type of request");
    }
}

request_t::request_t(const char* raw_data, size_t message_max_sz) {
    if (message_max_sz == 0 || raw_data == nullptr) {
        throw std::runtime_error("Unable to create request from invalid data");
    } else if (raw_data[0] == '\0') {
        throw std::runtime_error("Request: raw data is empty");
    }

    int i = static_cast<int>(req_type_e::HELLO_SERVER);
    int last = static_cast<int>(req_type_e::MAX_REQUEST_NUM);
    std::string header = "";
    for (; i < last; i++) {
        header = req_type_to_header(static_cast<req_type_e>(i));
        if (std::strncmp(raw_data, header.c_str(), header.size()) == 0) {
            break;
        }
    }
    if (i != last) {
        m_payload = raw_data;
        m_first_header_size = header.size();
        m_type = static_cast<req_type_e>(i);
    }
}

std::string request_t::req_type_to_header(req_type_e type) {
    switch (type) {
        case req_type_e::HELLO_SERVER: {
            return "SYN_SERVER";
        }
        case req_type_e::HELLO_NEIGHBOR: {
            return "SYN_N";
        }
        case req_type_e::ROLE_REQUEST: {
            return "ROLE_REQ";
        }
        case req_type_e::FILE_META_REQUEST: {
            return "FILE_META_REQ";
        }
        case req_type_e::DIFF_REQUEST: {
            return "DIFF_REQ";
        }
        case req_type_e::FIN_REQUEST: {
            return "FIN_REQ";
        }
        default: {
            return "UNKNOWN";
        }
    }
}

bool request_t::is_server_request() {
    return (m_type == req_type_e::HELLO_SERVER || m_type == req_type_e::ROLE_REQUEST ||
            m_type == req_type_e::FIN_REQUEST);
}

void request_t::build_hello_server() {
    m_payload = req_type_to_header(req_type_e::HELLO_SERVER);
    m_first_header_size = m_payload.size();
}

void request_t::build_hello_neighbor() {
    m_payload = req_type_to_header(req_type_e::HELLO_NEIGHBOR);
    m_first_header_size = m_payload.size();
}

void request_t::build_role_request(uint32_t group_id) {
    /**
     * By this request client asks:
     * "Am I should be active or passive in group with number <group_number> ?"
     */
    m_payload = req_type_to_header(req_type_e::ROLE_REQUEST);
    m_first_header_size = m_payload.size();
    add_group_number(group_id);
    std::cout << "Role request payload is \"" << m_payload << "\"" << std::endl;
}

void request_t::add_group_number(uint32_t group_id) {
    m_payload.append(";" GROUP_ID_HEADER);
    m_payload += std::to_string(group_id);
    m_payload += ";";
}

void request_t::build_file_meta_request() {
    m_payload = req_type_to_header(req_type_e::FILE_META_REQUEST);
    m_first_header_size = m_payload.size();
    // TODO: add info about path, size, last_line (for resolve "context split")
}

void request_t::build_diff_request() {
    m_payload = req_type_to_header(req_type_e::DIFF_REQUEST);
    m_first_header_size = m_payload.size();
    // TODO: could has big size, so we need fragmentation here -
    // devision one request on several parts (when it's more bytes, than MESSAGE_MAX_SIZE)
}

void request_t::build_fin_request() {
    m_payload = req_type_to_header(req_type_e::FIN_REQUEST);
    m_first_header_size = m_payload.size();
}

std::string_view request_t::payload() {
    std::string_view view(m_payload);
    return view;
}

uint32_t request_t::parse_group_id() const {
    uint32_t rv = INVALID_GROUP_ID_VALUE;
    size_t first_header_size = m_first_header_size + 1;
    if (m_payload.size() > first_header_size) {
        auto start = m_payload.find(GROUP_ID_HEADER, first_header_size);
        if (start != std::string_view::npos) {
            auto end = m_payload.find(";", start + sizeof(GROUP_ID_HEADER) - 1);
            if (end != std::string_view::npos) {
                start += sizeof(GROUP_ID_HEADER) - 1;
                uint32_t tmp_rv = 0;
                auto [_, ec] = std::from_chars(m_payload.data() + start, m_payload.data() + end, tmp_rv);
                if (ec == std::errc()) {
                    rv = tmp_rv;
                } else {
                    std::cerr << __PRETTY_FUNCTION__ << ": Failed to extract group id from payload" << std::endl;
                }
            } else {
                std::cerr << __PRETTY_FUNCTION__ << ": Failed to find end of group id header" << std::endl;
            }
        } else {
            std::cerr << __PRETTY_FUNCTION__ << ": Failed to find group id header" << std::endl;
        }
    } else {
        std::cerr << __PRETTY_FUNCTION__ << ": There isn't group ID header" << std::endl;
    }
    return rv;
}

void request_t::clear() {
    m_payload.clear();
    m_first_header_size = 0;
    m_type = req_type_e::UNKNOWN_REQUEST;
}

request_t::~request_t() {
    clear();
}
