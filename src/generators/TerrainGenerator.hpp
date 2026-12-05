#pragma once

#include <vector>

#include "Vector3.hpp"
#include "lib/FastNoiseLite.h"

#include "structures/MeshView.hpp"
#include "structures/TriangleIndex.hpp"

// one-shot generator
class TerrainGenerator {
  private:
    struct Grid {
        int width, height;
        std::vector<raylib::Vector3> positions;
        std::vector<TriangleIndex> triangles;

        Grid(int width, int height) : width(width), height(height) {
            positions.resize(width * height);
            triangles.reserve(2 * width * height);
        }

        raylib::Vector3 &at(int i, int j) {
            return positions[i * height + j];
        }

        void buildTriangles() {
            triangles.clear();
            for (int j = 0; j < height - 1; j++) {
                for (int i = 0; i < width - 1; i++) {
                    int a = i * height + j;
                    int b = a + 1;
                    int c = a + height;
                    int d = c + 1;
                    triangles.emplace_back(a, b, c);
                    triangles.emplace_back(b, d, c);
                }
            }
        }
    };

    Grid grid;

    std::vector<float> getNoise() {
        FastNoiseLite noise;
        noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
        noise.SetFrequency(0.01f);
        noise.SetFractalOctaves(3);
        noise.SetFractalLacunarity(1.65f);

        std::vector<float> data(grid.width * grid.height);
        for (int y = 0; y < grid.height; y++) {
            for (int x = 0; x < grid.width; x++) {
                data[x * grid.height + y] = noise.GetNoise((float)x, (float)y);
            }
        }
        return data;
    }

  public:
    TerrainGenerator(int size) : grid(size, size) {
        auto noise = getNoise();

        for (int i = 0; i < grid.width; i++) {
            for (int j = 0; j < grid.height; j++) {
                grid.at(i, j) = raylib::Vector3(
                    i - size / 2, noise[i * grid.width + j] * 10, j - size / 2
                );
            }
        }
    }

    const MeshView view() {
        grid.buildTriangles();
        return MeshView{
            grid.positions,
            grid.triangles,
        };
    }
};
