#include "assets/Texture3D.hpp"

#include <utility>

#include <external/glad.h>
#include <raylib.h>

namespace {

struct FormatInfo {
    GLint internalFormat;
    GLenum format, type;
    int bytesPerTexel;
};

FormatInfo formatInfo(Texture3D::Format format) {
    switch (format) {
    case Texture3D::FORMAT_RGB16F:
        return FormatInfo{GL_RGB16F, GL_RGB, GL_HALF_FLOAT, 6};
    case Texture3D::FORMAT_R8:
    default:
        return FormatInfo{GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1};
    }
}

} // namespace

Texture3D::Texture3D(
    const std::string &path,
    int width,
    int height,
    int depth,
    Format format,
    bool repeat
) {
    FormatInfo info = formatInfo(format);

    int size = 0;
    unsigned char *data = ::LoadFileData(path.c_str(), &size);
    if (!data || size != width * height * depth * info.bytesPerTexel) {
        ::TraceLog(LOG_WARNING, "TEXTURE3D: Invalid file [%s]", path.c_str());
        ::UnloadFileData(data);
        return;
    }

    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_3D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage3D(
        GL_TEXTURE_3D,
        0,
        info.internalFormat,
        width,
        height,
        depth,
        0,
        info.format,
        info.type,
        data
    );
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, wrap);
    glBindTexture(GL_TEXTURE_3D, 0);

    ::UnloadFileData(data);
}

Texture3D::Texture3D(Texture3D &&other) noexcept
    : id(std::exchange(other.id, 0)) {
}

Texture3D &Texture3D::operator=(Texture3D &&other) noexcept {
    if (this != &other) {
        unload();
        id = std::exchange(other.id, 0);
    }
    return *this;
}

Texture3D::~Texture3D() {
    unload();
}

void Texture3D::unload() {
    if (id != 0) {
        glDeleteTextures(1, &id);
        id = 0;
    }
}

void Texture3D::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_3D, id);
    glActiveTexture(GL_TEXTURE0);
}

void Texture3D::unbind(int unit) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_3D, 0);
    glActiveTexture(GL_TEXTURE0);
}
