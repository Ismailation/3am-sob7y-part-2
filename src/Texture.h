#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include <glad/glad.h>

class Texture
{
public:
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void bind(int unit = 0) const;
    GLuint id() const { return m_id; }
    bool hasAlpha() const { return m_hasAlpha; }

    // Textures are cached by path, so the same image is uploaded once.
    static std::shared_ptr<Texture> getOrLoad(const std::string& path, bool srgb = true);
    static std::shared_ptr<Texture> fromMemory(const unsigned char* data, int length, bool srgb = true);
    static std::shared_ptr<Texture> fromPixels(const unsigned char* pixels, int width, int height, bool srgb = true);
    static std::shared_ptr<Texture> getWhite();
    static std::shared_ptr<Texture> getFallback();

private:
    Texture() = default;

    bool loadFromFile(const std::string& path, bool srgb);
    void upload(const unsigned char* pixels, int width, int height, bool srgb);
    void release();

    GLuint m_id = 0;
    bool m_hasAlpha = false;
    std::string m_path;

    static std::unordered_map<std::string, std::shared_ptr<Texture>> s_cache;
    static std::shared_ptr<Texture> s_white;
    static std::shared_ptr<Texture> s_fallback;
};
