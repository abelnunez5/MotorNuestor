#include <glad/glad.h>
#include "Importers/TextureImporter.h"

#include <IL/il.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

#include "Core/FileSystem.h"
#include "Core/Log.h"

namespace {
    std::unordered_map<std::string, std::weak_ptr<Texture>> cache;
    std::unique_ptr<Texture> checker;

    constexpr uint32_t kTexMagic = 0x58544E4D;
    constexpr uint32_t kTexVersion = 1;
    constexpr uint32_t kChannels = 4;

    struct TexHeader {
        uint32_t magic = kTexMagic;
        uint32_t version = kTexVersion;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t channels = kChannels;
    };

    bool Decode(const std::string& path, std::vector<unsigned char>& outPixels, int& outWidth, int& outHeight)
    {
        std::vector<uint8_t> data;
        if (!FileSystem::ReadBinary(path, data)) {
            LOG_WARNING("Texture not found: %s", path.c_str());
            return false;
        }

        ILuint image = ilGenImage();
        ilBindImage(image);
        if (!ilLoadL(IL_TYPE_UNKNOWN, data.data(), static_cast<ILuint>(data.size()))) {
            LOG_WARNING("DevIL could not decode: %s", path.c_str());
            ilDeleteImage(image);
            return false;
        }
        ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);

        outWidth = ilGetInteger(IL_IMAGE_WIDTH);
        outHeight = ilGetInteger(IL_IMAGE_HEIGHT);
        const unsigned char* pixels = ilGetData();
        outPixels.assign(pixels, pixels + static_cast<size_t>(outWidth) * outHeight * kChannels);
        ilDeleteImage(image);
        return true;
    }

    void Flip(std::vector<unsigned char>& pixels, int width, int height, bool flipX, bool flipY)
    {
        const size_t rowSize = static_cast<size_t>(width) * kChannels;
        if (flipY)
            for (int y = 0; y < height / 2; ++y)
                std::swap_ranges(pixels.begin() + y * rowSize, pixels.begin() + (y + 1) * rowSize, pixels.begin() + (height - 1 - y) * rowSize);

        if (flipX)
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width / 2; ++x)
                    std::swap_ranges(pixels.begin() + y * rowSize + x * kChannels, pixels.begin() + y * rowSize + (x + 1) * kChannels,
                        pixels.begin() + y * rowSize + (width - 1 - x) * kChannels);
    }

    GLint ToGL(TextureImportOptions::Wrap wrap)
    {
        switch (wrap) {
        case TextureImportOptions::Wrap::MirroredRepeat: return GL_MIRRORED_REPEAT;
        case TextureImportOptions::Wrap::ClampToEdge: return GL_CLAMP_TO_EDGE;
        default: return GL_REPEAT;
        }
    }

    unsigned int Upload(const unsigned char* pixels, int w, int h, const TextureImportOptions& options)
    {
        const bool mipmaps = options.filter == TextureImportOptions::Filter::Mipmaps;
        const GLint magFilter = options.filter == TextureImportOptions::Filter::Nearest ? GL_NEAREST : GL_LINEAR;
        const GLint minFilter = mipmaps ? GL_LINEAR_MIPMAP_LINEAR : magFilter;

        GLuint id = 0;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, ToGL(options.wrap));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, ToGL(options.wrap));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        if (mipmaps)
            glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return id;
    }

    unsigned int Upload(const unsigned char* pixels, int w, int h)
    {
        return Upload(pixels, w, h, TextureImportOptions{});
    }
}

void TextureImporter::Init()
{
    ilInit();
    ilEnable(IL_ORIGIN_SET);
    ilOriginFunc(IL_ORIGIN_LOWER_LEFT);   // OpenGL espera v=0 abajo
    LOG("DevIL initialized");
}

void TextureImporter::CleanUp()
{
    cache.clear();
    checker.reset();
    ilShutDown();
}

std::shared_ptr<Texture> TextureImporter::Load(const std::string& path)
{
    if (auto it = cache.find(path); it != cache.end())
        if (auto alive = it->second.lock())
            return alive;

    std::vector<unsigned char> pixels;
    int w = 0;
    int h = 0;
    if (!Decode(path, pixels, w, h))
        return nullptr;
    const unsigned int id = Upload(pixels.data(), w, h);

    LOG("Texture loaded: %s (%dx%d)", path.c_str(), w, h);
    auto texture = std::make_shared<Texture>(id, w, h, path);
    cache[path] = texture;
    return texture;
}

const Texture& TextureImporter::GetChecker()
{
    if (!checker) {
        constexpr int size = 64;
        std::vector<unsigned char> pixels(size * size * 4);
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                const unsigned char c = (((i & 0x8) == 0) ^ ((j & 0x8) == 0)) * 255;
                unsigned char* p = &pixels[(i * size + j) * 4];
                p[0] = p[1] = p[2] = c;
                p[3] = 255;
            }
        }
        checker = std::make_unique<Texture>(Upload(pixels.data(), size, size), size, size, "[checker]");
    }
    return *checker;
}

bool TextureImporter::Import(const std::string& assetsPath, const std::string& libraryPath, const TextureImportOptions& options)
{
    std::vector<unsigned char> pixels;
    int width = 0;
    int height = 0;
    if (!Decode(assetsPath, pixels, width, height))
        return false;

    Flip(pixels, width, height, options.flipX, options.flipY);

    TexHeader header;
    header.width = static_cast<uint32_t>(width);
    header.height = static_cast<uint32_t>(height);

    std::vector<uint8_t> buffer(sizeof(TexHeader) + pixels.size());
    std::memcpy(buffer.data(), &header, sizeof(TexHeader));
    std::memcpy(buffer.data() + sizeof(TexHeader), pixels.data(), pixels.size());

    if (!FileSystem::WriteBinary(libraryPath, buffer)) {
        LOG_ERROR("Could not save texture '%s' to '%s'", assetsPath.c_str(), libraryPath.c_str());
        return false;
    }
    return true;
}

std::shared_ptr<Texture> TextureImporter::LoadFromLibrary(const std::string& libraryPath, const TextureImportOptions& options, const std::string& displayPath)
{
    std::vector<uint8_t> buffer;
    if (!FileSystem::ReadBinary(libraryPath, buffer) || buffer.size() < sizeof(TexHeader)) {
        LOG_ERROR("Could not read texture file '%s'", libraryPath.c_str());
        return nullptr;
    }

    TexHeader header;
    std::memcpy(&header, buffer.data(), sizeof(TexHeader));
    const size_t pixelsSize = static_cast<size_t>(header.width) * header.height * kChannels;
    if (header.magic != kTexMagic || header.version != kTexVersion || header.channels != kChannels
        || buffer.size() != sizeof(TexHeader) + pixelsSize) {
        LOG_ERROR("'%s' is not a valid texture file", libraryPath.c_str());
        return nullptr;
    }

    const int width = static_cast<int>(header.width);
    const int height = static_cast<int>(header.height);
    const unsigned int id = Upload(buffer.data() + sizeof(TexHeader), width, height, options);
    return std::make_shared<Texture>(id, width, height, displayPath);
}

std::vector<std::shared_ptr<Texture>> TextureImporter::GetLoaded()
{
    std::vector<std::shared_ptr<Texture>> loaded;
    for (const auto& entry : cache)
        if (std::shared_ptr<Texture> texture = entry.second.lock())
            loaded.push_back(std::move(texture));
    return loaded;
}
