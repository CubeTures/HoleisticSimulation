#pragma once

#include <vector>

#include "structures/Contact.hpp"
#include "structures/State.hpp"

inline void spherePlane(
    const State &si,
    const State &sj,
    std::vector<Contact> &contacts
) {
    raylib::Vector3 n = sj.orientation.col(1);
    float along = n.DotProduct(si.position - sj.position);
    float depth = si.scale - along;

    if (depth >= 0) {
        raylib::Vector3 closest = si.position - n * along;
        contacts.emplace_back(si.position, closest, n, depth);
    }
}
