#include "shaders/BlinnPhongShader.hpp"

#include <variant>

#include <raymath.h>

#include "arenas/Arena.hpp"
#include "graphics/MeshGraphics.hpp"
#include "graphics/PlaneGraphics.hpp"

void BlinnPhongShader::draw(const DrawContext &ctx) const {
    const Arena &arena = ctx.arena;

    for (const Mapping &m : arena._map) {
        if (const auto *g = std::get_if<MeshGraphics>(&arena.graphics[m.id])) {
            const auto *mat = std::get_if<Material>(&g->material);
            if (!mat) {
                continue;
            }

            const MeshAsset &asset = arena.assets.at(m.asset);
            setMaterial(*mat);
            bind(asset.model, *mat, arena.textures);
            g->draw(arena.entities[m.id], asset);
        } else if (const auto *g =
                       std::get_if<PlaneGraphics>(&arena.graphics[m.id])) {
            const auto *mat = std::get_if<Material>(&g->material);
            if (!mat) {
                continue;
            }

            ::BeginShaderMode(shader);
            setMaterial(*mat);
            const ::Matrix identity = ::MatrixIdentity();
            ::SetShaderValueMatrix(
                shader, shader.locs[SHADER_LOC_MATRIX_MODEL], identity
            );
            ::SetShaderValueMatrix(
                shader, shader.locs[SHADER_LOC_MATRIX_NORMAL], identity
            );
            g->draw(arena.entities[m.id], diffuseTexture(*mat, arena.textures));
            ::EndShaderMode();
        }
    }
}
