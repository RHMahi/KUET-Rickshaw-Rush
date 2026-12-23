// Web build: sf::Texture on WebGL 2 (used for font glyphs, the optional menu
// photo and F12 screenshots).
#include "Renderer.hpp"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Window/Window.hpp>

#include <SFML/System/Err.hpp>

#include <cmath>
#include <cstdint>
#include <ostream>
#include <utility>
#include <vector>

namespace
{
// Attaches a texture to a temporary framebuffer so it can be read or copied
class TextureFramebuffer
{
public:
    TextureFramebuffer(GLenum target, GLuint texture) : m_target(target)
    {
        glGenFramebuffers(1, &m_id);
        glBindFramebuffer(target, m_id);
        glFramebufferTexture2D(target, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    }
    ~TextureFramebuffer()
    {
        glBindFramebuffer(m_target, 0);
        glDeleteFramebuffers(1, &m_id);
    }
    TextureFramebuffer(const TextureFramebuffer&)            = delete;
    TextureFramebuffer& operator=(const TextureFramebuffer&) = delete;

private:
    GLenum m_target;
    GLuint m_id = 0;
};

// sf::Text compares these ids to notice that a font's texture was replaced
std::uint64_t nextCacheId()
{
    static std::uint64_t id = 0;
    return ++id;
}
} // namespace

namespace sf
{
Texture::Texture() : m_cacheId(nextCacheId()) {}

Texture::~Texture()
{
    if (!m_texture) return;
    web::flush();
    glDeleteTextures(1, &m_texture);
}

Texture::Texture(const Texture& copy) :
GlResource(copy),
m_isSmooth(copy.m_isSmooth),
m_isRepeated(copy.m_isRepeated),
m_cacheId(nextCacheId())
{
    if (copy.m_texture && resize(copy.getSize())) update(copy);
}

Texture& Texture::operator=(const Texture& right)
{
    Texture temp(right);
    swap(temp);
    return *this;
}

Texture::Texture(Texture&& right) noexcept : m_cacheId(nextCacheId()) { swap(right); }

Texture& Texture::operator=(Texture&& right) noexcept
{
    swap(right);
    return *this;
}

bool Texture::resize(Vector2u size, bool)
{
    if (size.x == 0 || size.y == 0 || size.x > getMaximumSize() || size.y > getMaximumSize())
    {
        err() << "Failed to resize texture, invalid size (" << size.x << "x" << size.y << ")" << std::endl;
        return false;
    }
    web::flush();
    m_size          = size;
    m_actualSize    = size;
    m_pixelsFlipped = false;
    if (!m_texture) glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    const GLint wrap   = m_isRepeated ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    const GLint filter = m_isSmooth ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    m_cacheId = nextCacheId();
    return true;
}

bool Texture::loadFromFile(const std::filesystem::path& filename, bool sRgb, const IntRect& area)
{
    Image image;
    return image.loadFromFile(filename) && loadFromImage(image, sRgb, area);
}

bool Texture::loadFromImage(const Image& image, bool sRgb, const IntRect& area)
{
    if (area.size.x != 0 && area.size.y != 0)
    {
        Image part(Vector2u(area.size));
        if (!part.copy(image, {0, 0}, area)) return false;
        return loadFromImage(part, sRgb);
    }
    if (!resize(image.getSize(), sRgb)) return false;
    update(image);
    return true;
}

Vector2u Texture::getSize() const { return m_size; }

Image Texture::copyToImage() const
{
    if (!m_texture) return {};
    web::flush();
    const std::size_t         rowBytes = std::size_t{m_size.x} * 4;
    std::vector<std::uint8_t> pixels(rowBytes * m_size.y);
    {
        const TextureFramebuffer source(GL_FRAMEBUFFER, m_texture);
        glReadPixels(0, 0, static_cast<GLsizei>(m_size.x), static_cast<GLsizei>(m_size.y), GL_RGBA, GL_UNSIGNED_BYTE,
                     pixels.data());
    }
    Image image(m_size, pixels.data());
    if (m_pixelsFlipped) image.flipVertically();
    return image;
}

void Texture::update(const std::uint8_t* pixels) { update(pixels, m_size, {0, 0}); }

void Texture::update(const std::uint8_t* pixels, Vector2u size, Vector2u dest)
{
    if (!pixels || !m_texture) return;
    web::flush();
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(dest.x), static_cast<GLint>(dest.y),
                    static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    m_pixelsFlipped = false;
}

void Texture::update(const Texture& texture) { update(texture, {0, 0}); }
void Texture::update(const Texture& texture, Vector2u dest) { update(texture.copyToImage(), dest); }
void Texture::update(const Image& image) { update(image, {0, 0}); }
void Texture::update(const Image& image, Vector2u dest) { update(image.getPixelsPtr(), image.getSize(), dest); }
void Texture::update(const Window& window) { update(window, {0, 0}); }

void Texture::update(const Window& window, Vector2u dest)
{
    if (!m_texture) return;
    web::flush();
    const auto  size  = Vector2i(window.getSize());
    const auto  to    = Vector2i(dest);
    const float scale = web::pixelRatio();
    const TextureFramebuffer target(GL_DRAW_FRAMEBUFFER, m_texture);
    glBlitFramebuffer(0, 0, static_cast<GLint>(std::lround(size.x * scale)), static_cast<GLint>(std::lround(size.y * scale)),
                      to.x, to.y, to.x + size.x, to.y + size.y, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    m_pixelsFlipped = true;
}

void Texture::setSmooth(bool smooth)
{
    if (smooth == m_isSmooth) return;
    m_isSmooth = smooth;
    if (!m_texture) return;
    web::flush();
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
}

bool Texture::isSmooth() const { return m_isSmooth; }
bool Texture::isSrgb() const { return false; }
bool Texture::isRepeated() const { return m_isRepeated; }

unsigned int Texture::getMaximumSize()
{
    static const unsigned int size = []
    {
        web::ensureContext();
        GLint value = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &value);
        return static_cast<unsigned int>(value);
    }();
    return size;
}

void Texture::swap(Texture& right) noexcept
{
    std::swap(m_size, right.m_size);
    std::swap(m_actualSize, right.m_actualSize);
    std::swap(m_texture, right.m_texture);
    std::swap(m_isSmooth, right.m_isSmooth);
    std::swap(m_isRepeated, right.m_isRepeated);
    std::swap(m_pixelsFlipped, right.m_pixelsFlipped);
    std::swap(m_cacheId, right.m_cacheId);
}

void swap(Texture& left, Texture& right) noexcept { left.swap(right); }
} // namespace sf
