#pragma once

#include <vector>

#include "structures/Contact.hpp"
#include "structures/State.hpp"

inline void sphereSphere(
    const State &si,
    const State &sj,
    std::vector<Contact> &contacts
) {
    float dist = si.position.Distance(sj.position);
    if (dist <= si.scale + sj.scale) {
        raylib::Vector3 n = (si.position - sj.position).Normalize();
        raylib::Vector3 a = si.position - n * si.scale;
        raylib::Vector3 b = sj.position + n * sj.scale;
        contacts.emplace_back(a, b, n, si.scale + sj.scale - dist);
    }
}
