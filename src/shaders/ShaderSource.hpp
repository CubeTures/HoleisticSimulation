#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include <raylib.h>
// include raylib first
#include <Shader.hpp>

inline std::string loadShaderSource(const std::filesystem::path &path) {
    constexpr std::string_view directive = "#include \"";

    std::ifstream file(path);
    if (!file) {
        ::TraceLog(LOG_WARNING, "SHADER: Missing file [%s]", path.c_str());
        return "";
    }

    std::stringstream source;
    std::string line;
    while (std::getline(file, line)) {
        if (line.starts_with(directive)) {
            size_t end = line.find('"', directive.size());
            std::string name =
                line.substr(directive.size(), end - directive.size());
            source << loadShaderSource(path.parent_path() / name);
        } else {
            source << line << '\n';
        }
    }
    return source.str();
}

inline raylib::Shader loadShader(
    const std::filesystem::path &vertex,
    const std::filesystem::path &fragment
) {
    return raylib::Shader::LoadFromMemory(
        loadShaderSource(vertex), loadShaderSource(fragment)
    );
}
