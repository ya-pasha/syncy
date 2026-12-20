#pragma once

struct movable {
    movable() = default;
    virtual ~movable() = default;

    movable(movable&& other) = default;
    movable& operator=(movable&&) = default;
};
