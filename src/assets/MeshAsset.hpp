#pragma once

#include <unordered_map>
#include <vector>

#include "MeshUnmanaged.hpp"
#include "Model.hpp"
#include "Vector3.hpp"

#include "assets/BVH.hpp"
#include "structures/Mat3.hpp"
#include "structures/MeshView.hpp"
#include "structures/Triangle.hpp"
#include "structures/TriangleIndex.hpp"

class MeshAsset {
  private:
    static constexpr float TEXCOORD_SCALE = 0.1f;

    static raylib::MeshUnmanaged buildMesh(const MeshView &view);
    void loadModel();
    void buildTangents();
    void setTraits();
    void buildBVH();

  public:
    raylib::Model model;

    std::vector<raylib::Vector3> positions;
    std::vector<TriangleIndex> triangles;
    std::vector<Triangle> normals;

    raylib::Vector3 centerOfMass;
    Mat3 unitMoment, unitMomentInv;

    BVH bvh;

    MeshAsset(std::string filename) : model(RES_DIR + filename) {
        buildTangents();
        loadModel();
        setTraits();
        buildBVH();
    }

    MeshAsset(const MeshView &view) : model(buildMesh(view)) {
        buildTangents();
        loadModel();
        setTraits();
        buildBVH();
    }

    Triangle triangle(int t) const {
        const TriangleIndex &tri = triangles[t];
        return Triangle{
            positions[tri.i],
            positions[tri.j],
            positions[tri.k],
        };
    }

    void walkPoint(
        const State &state,
        const State &other,
        const raylib::Vector3 point,
        std::vector<int> &out
    ) const;

    void walkTrees(
        const State &state,
        const State &other,
        const MeshAsset &assetOther,
        std::unordered_map<int, std::vector<int>> &out
    ) const;
};
