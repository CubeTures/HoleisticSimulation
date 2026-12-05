#pragma once

#include <optional>
#include <vector>

#include "Vector3.hpp"

#include "assets/MeshAsset.hpp"
#include "structures/Contact.hpp"
#include "structures/State.hpp"

inline void sphereMesh(
    const State &si,
    const State &sj,
    const MeshAsset &mj,
    std::vector<Contact> &contacts
) {
    std::vector<int> vertices;
    mj.walkPoint(sj, si, raylib::Vector3::Zero(), vertices);

    std::optional<Contact> contact = std::nullopt;
    for (const int j : vertices) {
        raylib::Vector3 pos =
            sj.orientation.transpose() * (si.position - sj.position) / sj.scale;

        const Triangle tri = mj.triangle(j);
        raylib::Vector3 pointClosest = tri.closestPoint(pos);
        float distClosest = pointClosest.Distance(pos);
        raylib::Vector3 n = tri.normal();
        float along = n.DotProduct(pos - tri.a);

        float distWorld = distClosest * sj.scale;
        if (distWorld <= si.scale) {
            float depth = 0;
            if (along >= 0) {
                depth = si.scale - distWorld;
            } else {
                // penetrated past center
                depth = distWorld + si.scale;
            }

            if (!contact.has_value() || depth >= contact->depth) {
                n = sj.orientation * n;
                raylib::Vector3 a = si.position - n * si.scale;
                raylib::Vector3 b =
                    sj.orientation * (pointClosest * sj.scale) + sj.position;

                contact = Contact{a, b, n, depth};
            }
        }
    }

    if (contact.has_value()) {
        contacts.push_back(contact.value());
    }
}
