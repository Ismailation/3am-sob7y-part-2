#include "Texture.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

std::unordered_map<std::string, std::shared_ptr<Texture>> Texture::s_cache;
std::shared_ptr<Texture> Texture::s_white;
std::shared_ptr<Texture> Texture::s_fallback;

Texture::~Texture()
{
    release();
}

void Texture::bind(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}

std::shared_ptr<Texture> Texture::getOrLoad(const std::string& path, bool srgb)
{
    const std::string key = path + (srgb ? "|srgb" : "|linear");

    const auto it = s_cache.find(key);
    if (it != s_cache.end())
        return it->second;

    auto texture = std::shared_ptr<Texture>(new Texture());
    if (!texture->loadFromFile(path, srgb))
    {
        std::cerr << "[Texture] Could not load '" << path << "', using fallback.\n";
        return getFallback();
    }

    s_cache[key] = texture;
    return texture;
}

std::shared_ptr<Texture> Texture::fromMemory(const unsigned char* data, int length, bool srgb)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load_from_memory(data, length, &width, &height, &channels, 4);
    if (!pixels)
    {
        std::cerr << "[Texture] Could not decode embedded texture: " << stbi_failure_reason() << "\n";
        return getFallback();
    }

    auto texture = std::shared_ptr<Texture>(new Texture());
    texture->m_hasAlpha = (channels == 4);
    texture->upload(pixels, width, height, srgb);
    stbi_image_free(pixels);
    return texture;
}

std::shared_ptr<Texture> Texture::fromPixels(const unsigned char* pixels, int width, int height, bool srgb)
{
    if (!pixels || width <= 0 || height <= 0)
        return getFallback();

    auto texture = std::shared_ptr<Texture>(new Texture());
    texture->m_hasAlpha = true;
    texture->upload(pixels, width, height, srgb);
    return texture;
}

std::shared_ptr<Texture> Texture::getWhite()
{
    if (s_white)
        return s_white;

    const unsigned char pixels[] = {
        255, 255, 255, 255,
    };

    s_white = std::shared_ptr<Texture>(new Texture());
    s_white->upload(pixels, 1, 1, true);
    return s_white;
}

std::shared_ptr<Texture> Texture::getFallback()
{
    if (s_fallback)
        return s_fallback;

    // Small checkerboard so a missing texture is obvious but harmless.
    const unsigned char pixels[] = {
        255, 0, 255, 255,   40, 40, 40, 255,
        40, 40, 40, 255,    255, 0, 255, 255,
    };

    s_fallback = std::shared_ptr<Texture>(new Texture());
    s_fallback->upload(pixels, 2, 2, true);
    return s_fallback;
}

bool Texture::loadFromFile(const std::string& path, bool srgb)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!pixels)
    {
        std::cerr << "[Texture] stb_image failed for '" << path << "': " << stbi_failure_reason() << "\n";
        return false;
    }

    m_hasAlpha = (channels == 4);
    upload(pixels, width, height, srgb);
    stbi_image_free(pixels);

    m_path = path;
    return true;
}

void Texture::upload(const unsigned char* pixels, int width, int height, bool srgb)
{
    release();

    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8,
                 width,
                 height,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 pixels);

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::release()
{
    if (m_id != 0)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }
}
