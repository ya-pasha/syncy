#include <iostream>
#include <cstring>

#include "response.hpp"

response_t::response_t(response_t&& other) {
    m_payload = other.m_payload;
    m_type = other.m_type;
    m_extra_payloads_start_idx = other.m_extra_payloads_start_idx;

    other.clear();
}

response_t& response_t::operator=(response_t&& other) {
    m_payload = other.m_payload;
    m_type = other.m_type;
    m_extra_payloads_start_idx = other.m_extra_payloads_start_idx;

    other.clear();
    return *this;
}

response_t::response_t(resp_type_e type) {
    if (type == resp_type_e::UNKNOWN_ANSWER) {
        throw std::runtime_error("Invalid response type");
    }
    m_type = type;
    switch (m_type) {
        case resp_type_e::SERVER_ACK:
            std::cout << __PRETTY_FUNCTION__ << ": Server hello answer" << std::endl;
            build_server_ack();
            break;
        case resp_type_e::CLIENT_ACK:
            std::cout << __PRETTY_FUNCTION__ << ": Client (neighbor) hello answer" << std::endl;
            build_client_ack();
            break;
        case resp_type_e::ROLE_ANSWER:
            std::cout << __PRETTY_FUNCTION__ << ": Server role answer" << std::endl;
            build_role_answr();
            break;
        case resp_type_e::FILE_META_ANSWER:
            std::cout << __PRETTY_FUNCTION__ << ": File meta answer" << std::endl;
            build_file_meta_answr();
            break;
        case resp_type_e::DIFF_ANSWER:
            std::cout << __PRETTY_FUNCTION__ << ": Diff answer" << std::endl;
            build_diff_answr();
            break;
        case resp_type_e::FIN_ACK:
            std::cout << __PRETTY_FUNCTION__ << ": Final ACK" << std::endl;
            build_fin_ack();
            break;
        default:
            throw std::runtime_error("Invalid type of response");
    }
}

response_t::response_t(const char* raw_data, size_t message_max_sz) {
    if (message_max_sz == 0 || raw_data == nullptr) {
        throw std::runtime_error("Unable to create response from invalid data");
    } else if (raw_data[0] == '\0') {
        throw std::runtime_error("Response: raw data is empty");
    }

    int i = static_cast<int>(resp_type_e::SERVER_ACK);
    int last = static_cast<int>(resp_type_e::MAX_RESPONSE_NUM);
    std::string header = "";
    for (; i < last; i++) {
        header = resp_type_to_header(static_cast<resp_type_e>(i));
        if (std::strncmp(raw_data, header.c_str(), header.size()) == 0) {
            m_payload = header;
            break;
        }
    }
    if (i != last) {
        m_type = static_cast<resp_type_e>(i);
        if (m_type == resp_type_e::ROLE_ANSWER && header.size() < message_max_sz) {
            std::string_view extra_payload(raw_data + header.size(), raw_data + message_max_sz);
            m_payload.append(extra_payload);
        }
    }
}

std::string response_t::resp_type_to_header(resp_type_e type) {
    switch (type) {
        case resp_type_e::SERVER_ACK: {
            return "SERVER_ACK";
        }
        case resp_type_e::CLIENT_ACK: {
            return "N_ACK";
        }
        case resp_type_e::ROLE_ANSWER: {
            return "ROLE_ANS;";
        }
        case resp_type_e::FILE_META_ANSWER: {
            return "FILE_META_ANS;";
        }
        case resp_type_e::DIFF_ANSWER: {
            return "DIFF_ANS;";
        }
        case resp_type_e::FIN_ACK: {
            return "FIN_ACK";
        }
        default:
            return "UNKNOWN";
    }
}

void response_t::build_server_ack() {
    m_payload = resp_type_to_header(resp_type_e::SERVER_ACK);
}

void response_t::build_client_ack() {
    m_payload = resp_type_to_header(resp_type_e::CLIENT_ACK);
}

void response_t::build_role_answr() {
    m_payload = resp_type_to_header(resp_type_e::ROLE_ANSWER);
    std::cout << __PRETTY_FUNCTION__ << ": " << m_payload << std::endl;
}

void response_t::build_file_meta_answr() {
    m_payload = resp_type_to_header(resp_type_e::FILE_META_ANSWER);
}

void response_t::build_diff_answr() {
    m_payload = resp_type_to_header(resp_type_e::DIFF_ANSWER);
}

void response_t::build_fin_ack() {
    m_payload = resp_type_to_header(resp_type_e::FIN_ACK);
    std::cout << __PRETTY_FUNCTION__ << ": " << m_payload << std::endl;
}

void response_t::append_to_payload(const std::string& extra_info) {
    m_extra_payloads_start_idx = m_payload.size();
    m_payload.append(extra_info);
}

bool response_t::reset_extra_payload() {
    bool rv = true;

    if (m_extra_payloads_start_idx != 0) {
        const auto it = m_payload.begin() + m_extra_payloads_start_idx;
        if (m_payload.erase(it, m_payload.end()) != m_payload.end()) {
            m_extra_payloads_start_idx = 0;
        } else {
            rv = false;
        }
    }
    return rv;
}

std::string_view response_t::payload() {
    std::string_view view(m_payload);
    return view;
}

uint32_t response_t::get_extra_payload_idx() {
    return m_extra_payloads_start_idx;
}

response_t::~response_t() {
    clear();
}

void response_t::clear() {
    m_payload.clear();
    m_extra_payloads_start_idx = 0;
    m_type = resp_type_e::UNKNOWN_ANSWER;
}
