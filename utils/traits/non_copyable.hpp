#pragma once

namespace traits {

struct non_copyable {
    non_copyable() = default;
    virtual ~non_copyable() = default;

    non_copyable(const non_copyable&) = delete;
    non_copyable& operator=(const non_copyable&) = delete;
};

};  // namespace traits
