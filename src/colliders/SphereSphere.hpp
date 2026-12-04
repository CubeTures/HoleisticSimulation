#pragma once

#include <vector>

#include "structures/Contact.hpp"
#include "structures/State.hpp"

inline void sphereSphere(
    const State &si,
    const State &sj,
    std::vector<Contact> &contacts
) {
    if (si.position.Distance(sj.position) <= si.scale + sj.scale) {
        raylib::Vector3 n = (si.position - sj.position).Normalize();
        raylib::Vector3 a = (sj.position - si.position).Normalize() * si.scale;
        raylib::Vector3 b = n * sj.scale;
        contacts.emplace_back(a, b, n, a.Distance(b));
    }
}
