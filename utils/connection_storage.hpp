#pragma once

#include <map>
#include <set>
#include <sstream>

#include "connection.hpp"

using group_t = std::uint32_t;
template <typename T>
using conn_member_iterator = std::map<T, group_t, connection_t::less_t>::iterator;
template <typename T>
using conn_member_it_and_existence = std::pair<conn_member_iterator<T>, bool>;

// TODO: test this
template <typename T>
struct connection_storage_t {
    connection_storage_t() = default;

    ~connection_storage_t() {
        if (!is_empty()) {
            clear();
        }
    }

    connection_storage_t(const connection_storage_t& other) = delete;
    connection_storage_t(connection_storage_t&& other) = delete;
    connection_storage_t& operator=(const connection_storage_t& other) = delete;
    connection_storage_t& operator=(connection_storage_t&& other) = delete;

    static connection_storage_t<T>& get() {
        static connection_storage_t<T> storage;
        return storage;
    }

    bool add_conn(const T& conn, group_t gid) {
        bool added = true;

        if (m_groups.find(gid) == m_groups.end()) {
            m_groups[gid] = {};
            m_groups.at(gid).insert(conn);
            m_memberships.emplace(conn, gid);
        } else if (m_memberships.find(conn) == m_memberships.end()) {
            m_groups[gid].insert(conn);
            m_memberships.emplace(conn, gid);
        } else {
            added = false;
        }

        return added;
    }

    bool del_conn(const T& conn) {
        bool deleted = false;
        group_t group_id = INVALID_GROUP_ID_VALUE;
        auto member_it = m_memberships.find(conn);

        if (member_it != m_memberships.end()) {
            group_id = member_it->second;
            auto group_it = m_groups.find(group_id);

            if (group_it != m_groups.end()) {
                auto& conns = group_it->second;
                auto conn_it = conns.find(conn);
                if (conn_it != conns.end()) {
                    m_memberships.erase(member_it);
                    conns.erase(conn_it);
                    if (m_groups.at(group_id).empty()) {
                        m_groups.erase(group_id);
                    }
                    deleted = true;
                }
            }
        }
        return deleted;
    }

    void clear() {
        m_groups.clear();
        m_memberships.clear();
    }

    bool is_empty() { return (m_groups.empty() && m_memberships.empty()); }

    const std::map<group_t, std::set<T, connection_t::less_t>>& get_groups() const { return m_groups; }

    const std::map<T, group_t, connection_t::less_t>& get_memberships() const { return m_memberships; }

    conn_member_it_and_existence<T> find(const connection_view_t& view) {
        bool is_exists = false;
        auto it = m_memberships.find(view);
        if (it != m_memberships.end()) {
            is_exists = true;
        }
        return std::make_pair(it, is_exists);
    }

    bool check(const connection_view_t& view) { return m_memberships.find(view) != m_memberships.end(); }

    bool check(const T& conn) { return m_memberships.find(conn) != m_memberships.end(); }

    size_t get_size_of_group(const group_t gid) {
        size_t size = 0;
        auto it = m_groups.find(gid);
        if (it != m_groups.end()) {
            size = m_groups.at(gid).size();
        }
        return size;
    }

    bool update(const T& conn, group_t gid) {
        bool rv = true;
        if (check(conn) == true) {
            rv = del_conn(conn);
        }
        if (rv) {
            rv = add_conn(conn, gid);
        }
        return rv;
    }

    const std::set<T, connection_t::less_t>* get_neighbors_by_gid(group_t gid) {
        auto it = m_groups.find(gid);
        if (it != m_groups.end()) {
            return &it->second;
        } else {
            return nullptr;
        }
    }

    std::string to_string() {
        std::stringstream out;
        out << "memberships: " << std::endl;
        for (const auto& [conn, gid] : m_memberships) {
            out << "gid: " << gid << ", " << "conn: " << conn.to_string() << std::endl;
        }
        return out.str();
    }

private:
    std::map<group_t, std::set<T, connection_t::less_t>> m_groups;
    std::map<T, group_t, connection_t::less_t> m_memberships;
};
