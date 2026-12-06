#pragma once

#include <string>

class Texture3D {
  private:
    unsigned int id = 0;

    void unload();

  public:
    enum Format {
        FORMAT_R8 = 0,
        FORMAT_RGB16F = 1,
    };

    Texture3D() = default;
    Texture3D(
        const std::string &path,
        int width,
        int height,
        int depth,
        Format format,
        bool repeat
    );

    Texture3D(const Texture3D &) = delete;
    Texture3D &operator=(const Texture3D &) = delete;
    Texture3D(Texture3D &&other) noexcept;
    Texture3D &operator=(Texture3D &&other) noexcept;
    ~Texture3D();

    void bind(int unit) const;
    static void unbind(int unit);
};
