#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "Vector3.hpp"
#include "lib/FastNoiseLite.h"
#include "lib/Random.hpp"

#include "structures/MeshView.hpp"
#include "structures/TriangleIndex.hpp"

// one-shot generator
class TerrainGenerator {
  private:
    static constexpr int SEED = 1337;

    struct Grid {
        int width, height;
        std::vector<raylib::Vector3> positions;
        std::vector<float> layers;
        std::map<std::tuple<int, int, int>, int> cuts;

        Grid(int width, int height) : width(width), height(height) {
            positions.resize(width * height);
            layers.resize(width * height);
        }

        raylib::Vector3 &at(int i) {
            return positions[i];
        }

        raylib::Vector3 at(int i, int j) const {
            return positions[i * height + j];
        }

        raylib::Vector3 &at(int i, int j) {
            return positions[i * height + j];
        }

        float &layer(int i) {
            return layers[i];
        }

        float &layer(int i, int j) {
            return layers[i * height + j];
        }

        void buildSections(
            std::vector<std::vector<TriangleIndex>> &sectionTriangles,
            const std::vector<float> &sectionThresholds
        ) {
            int threshold[3];
            for (int j = 0; j < height - 1; j++) {
                for (int i = 0; i < width - 1; i++) {
                    int a = i * height + j;
                    int b = a + 1;
                    int c = a + height;
                    int d = c + 1;

                    for (TriangleIndex tri : {
                             TriangleIndex{a, b, c},
                             TriangleIndex{b, d, c},
                         }) {
                        if (straddles(sectionThresholds, tri, threshold)) {
                            cut(sectionThresholds,
                                tri,
                                threshold,
                                sectionTriangles);
                        } else {
                            sectionTriangles[threshold[0]].push_back(tri);
                        }
                    }
                }
            }
        }

        inline bool straddles(
            const std::vector<float> sectionThresholds,
            const TriangleIndex &tri,
            int threshold[3]
        ) {
            threshold[0] = 0;
            threshold[1] = 0;
            threshold[2] = 0;

            for (int i = 0; i < sectionThresholds.size(); i++) {
                if (layer(tri.i) > sectionThresholds[i]) {
                    threshold[0] = i + 1;
                }
                if (layer(tri.j) > sectionThresholds[i]) {
                    threshold[1] = i + 1;
                }
                if (layer(tri.k) > sectionThresholds[i]) {
                    threshold[2] = i + 1;
                }
            }

            return !(
                threshold[0] == threshold[1] && threshold[1] == threshold[2] &&
                threshold[2] == threshold[0]
            );
        }

        inline void cut(
            const std::vector<float> &sectionThresholds,
            const TriangleIndex &tri,
            const int threshold[3],
            std::vector<std::vector<TriangleIndex>> &sectionTriangles
        ) {
            int lo = std::min({threshold[0], threshold[1], threshold[2]});
            int hi = std::max({threshold[0], threshold[1], threshold[2]});

            std::vector<TriangleIndex> remaining{tri}, above;
            for (int level = lo + 1; level <= hi; level++) {
                above.clear();
                for (const TriangleIndex &piece : remaining) {
                    split(
                        piece,
                        level,
                        sectionThresholds[level - 1],
                        sectionTriangles[level - 1],
                        above
                    );
                }
                std::swap(remaining, above);
            }

            for (const TriangleIndex &piece : remaining) {
                emit(sectionTriangles[hi], piece.i, piece.j, piece.k);
            }
        }

        inline void split(
            const TriangleIndex &tri,
            int level,
            float value,
            std::vector<TriangleIndex> &below,
            std::vector<TriangleIndex> &above
        ) {
            int a = tri.i, b = tri.j, c = tri.k;
            bool ia = layer(a) > value;
            bool ib = layer(b) > value;
            bool ic = layer(c) > value;

            if (ia == ib && ib == ic) {
                emit(ia ? above : below, a, b, c);
                return;
            }

            if (ia == ib) {
                std::tie(a, b, c) = std::make_tuple(c, a, b);
            } else if (ia == ic) {
                std::tie(a, b, c) = std::make_tuple(b, c, a);
            }

            bool lone = layer(a) > value;
            std::vector<TriangleIndex> &loneSide = lone ? above : below;
            std::vector<TriangleIndex> &pairSide = lone ? below : above;

            int ab = edgeCut(a, b, level, value);
            int ac = edgeCut(a, c, level, value);

            emit(loneSide, a, ab, ac);
            emit(pairSide, ab, b, c);
            emit(pairSide, ab, c, ac);
        }

        inline int edgeCut(int a, int b, int level, float value) {
            auto key = std::make_tuple(std::min(a, b), std::max(a, b), level);
            auto it = cuts.find(key);
            if (it != cuts.end()) {
                return it->second;
            }

            float va = layer(a), vb = layer(b);
            float t = (value - va) / (vb - va);
            raylib::Vector3 p = at(a) + (at(b) - at(a)) * t;
            positions.push_back(p);
            layers.push_back(value);

            int index = positions.size() - 1;
            cuts.emplace(key, index);
            return index;
        }

        inline void emit(std::vector<TriangleIndex> &out, int a, int b, int c) {
            raylib::Vector3 n = (at(b) - at(a)).CrossProduct(at(c) - at(a));
            if (n.LengthSqr() > 1e-4f) {
                out.push_back({a, b, c});
            }
        }
    };

    Grid grid;
    int scale;
    std::vector<std::vector<TriangleIndex>> sectionTriangles;
    std::vector<float> sectionThresholds;

  public:
    TerrainGenerator(int size, int scale, std::vector<float> sectionThresholds)
        : grid(size, size), scale(scale), sectionThresholds(sectionThresholds) {
        FastNoiseLite noise;
        noise.SetSeed(SEED);
        noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
        noise.SetFractalType(FastNoiseLite::FractalType_FBm);
        noise.SetFrequency(0.01f);
        noise.SetFractalOctaves(3);
        noise.SetFractalLacunarity(1.65f);

        FastNoiseLite sectionNoise;
        sectionNoise.SetSeed(SEED + 1);
        sectionNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
        sectionNoise.SetFractalType(FastNoiseLite::FractalType_FBm);
        sectionNoise.SetFrequency(0.04f);
        sectionNoise.SetFractalOctaves(3);

        for (int i = 0; i < grid.width; i++) {
            for (int j = 0; j < grid.height; j++) {
                float h = noise.GetNoise((float)i * 3, (float)j * 3);
                float sign = h > 0 ? 1 : -1;
                h = sign * pow(abs(h) * 1.2, 3) * 5;
                grid.at(i, j) = raylib::Vector3(
                    (i - size / 2) * scale, h * 2, (j - size / 2) * scale
                );
                grid.layer(i, j) = sectionNoise.GetNoise((float)i, (float)j);
            }
        }

        sectionTriangles.resize(4);
        grid.buildSections(sectionTriangles, sectionThresholds);
    }

    const MeshView view(int pos) const {
        return MeshView{
            grid.positions,
            sectionTriangles[pos],
        };
    }

    float heightAt(raylib::Vector3 p) const {
        int i = (p.x / scale) + grid.width / 2;
        int j = (p.z / scale) + grid.height / 2;
        return grid.at(i, j).y;
    }

    float surfaceHeight(raylib::Vector3 p) const {
        float x = p.x / scale + grid.width / 2;
        float z = p.z / scale + grid.height / 2;
        int i = std::clamp(static_cast<int>(std::floor(x)), 0, grid.width - 2);
        int j = std::clamp(static_cast<int>(std::floor(z)), 0, grid.height - 2);
        float u = x - i, v = z - j;

        float a = grid.at(i, j).y;
        float b = grid.at(i, j + 1).y;
        float c = grid.at(i + 1, j).y;
        float d = grid.at(i + 1, j + 1).y;

        if (u + v <= 1) {
            return a + (c - a) * u + (b - a) * v;
        }
        return d + (b - d) * (1 - u) + (c - d) * (1 - v);
    }

    raylib::Vector3 newFlagPosition() {
        std::vector<std::pair<int, int>> possible;

        for (int i = 1; i < grid.width - 1; i++) {
            for (int j = 0; j < grid.height - 1; j++) {
                float l = grid.layer(i, j);
                if (l > sectionThresholds[0] && l < sectionThresholds[1]) {
                    possible.push_back({i, j});
                }
            }
        }

        std::uniform_int_distribution<size_t> dist(0, possible.size());
        size_t index = dist(Random::gen());
        auto [i, j] = possible[index];
        return grid.at(i, j);
    }

    std::vector<raylib::Vector3> newTreePositions() {
        std::vector<std::pair<int, int>> possible;

        for (int i = 1; i < grid.width - 1; i++) {
            for (int j = 0; j < grid.height - 1; j++) {
                float l = grid.layer(i, j);
                if (l > sectionThresholds[1]) {
                    possible.push_back({i, j});
                }
            }
        }

        std::vector<raylib::Vector3> trees;
        std::uniform_real_distribution<float> dist(0, 1);
        for (auto [i, j] : possible) {
            float prob = dist(Random::gen());
            if (prob > .25) {
                continue;
            }

            float x = (dist(Random::gen()) - 0.5f) * scale;
            float z = (dist(Random::gen()) - 0.5f) * scale;
            raylib::Vector3 pos = grid.at(i, j);
            pos.x += x;
            pos.z += z;
            pos.y = surfaceHeight(pos) - 0.5f - dist(Random::gen()) * 0.5;
            trees.push_back(pos);
        }

        return trees;
    }
};
