// Web build: sf::RenderTarget on WebGL 2. Browsers don't have the
// fixed-function OpenGL that SFML's own RenderTarget.cpp uses.
#include "Renderer.hpp"

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Vertex.hpp>

#include <emscripten/html5.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
struct BatchVertex
{
    float        x, y;
    std::uint8_t r, g, b, a;
    float        u, v;
};

// Marks a vertex without a texture. Lets plain shapes share a batch with text.
constexpr float kNoTexture = -1.0e6f;
constexpr std::size_t kMaxVertices = 65000;   // indices are 16-bit

const char* const kVertexShader = R"(#version 300 es
precision highp float;
uniform mat4 uView;
layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec2 aTexCoord;
out vec4 vColor;
out vec2 vTexCoord;
void main() {
    vColor = aColor;
    vTexCoord = aTexCoord;
    gl_Position = uView * vec4(aPosition, 0.0, 1.0);
})";

const char* const kFragmentShader = R"(#version 300 es
precision highp float;
uniform sampler2D uTexture;
in vec4 vColor;
in vec2 vTexCoord;
out vec4 fragColor;
void main() {
    vec4 texel = texture(uTexture, vTexCoord);
    fragColor = vTexCoord.x < -1.0e5 ? vColor : vColor * texel;
})";

GLuint program = 0, vao = 0, vbo = 0, ibo = 0, whiteTexture = 0;
GLint  viewUniform = -1;
float  ratio = 1.f;

std::vector<BatchVertex>   vertices;
std::vector<std::uint16_t> indices;
GLenum                     batchMode    = GL_TRIANGLES;
GLuint                     batchTexture = 0;   // 0: no texture needed so far
sf::BlendMode              batchBlend   = sf::BlendAlpha;

GLuint compile(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[512] = {};
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        std::cerr << "[WEB] Shader error: " << log << "\n";
        std::abort();
    }
    return shader;
}

GLenum toGl(sf::BlendMode::Factor factor)
{
    using Factor = sf::BlendMode::Factor;
    switch (factor)
    {
        case Factor::Zero:             return GL_ZERO;
        case Factor::One:              return GL_ONE;
        case Factor::SrcColor:         return GL_SRC_COLOR;
        case Factor::OneMinusSrcColor: return GL_ONE_MINUS_SRC_COLOR;
        case Factor::DstColor:         return GL_DST_COLOR;
        case Factor::OneMinusDstColor: return GL_ONE_MINUS_DST_COLOR;
        case Factor::SrcAlpha:         return GL_SRC_ALPHA;
        case Factor::OneMinusSrcAlpha: return GL_ONE_MINUS_SRC_ALPHA;
        case Factor::DstAlpha:         return GL_DST_ALPHA;
        case Factor::OneMinusDstAlpha: return GL_ONE_MINUS_DST_ALPHA;
    }
    return GL_ZERO;
}

GLenum toGl(sf::BlendMode::Equation equation)
{
    using Equation = sf::BlendMode::Equation;
    switch (equation)
    {
        case Equation::Add:             return GL_FUNC_ADD;
        case Equation::Subtract:        return GL_FUNC_SUBTRACT;
        case Equation::ReverseSubtract: return GL_FUNC_REVERSE_SUBTRACT;
        case Equation::Min:             return GL_MIN;
        case Equation::Max:             return GL_MAX;
    }
    return GL_FUNC_ADD;
}
} // namespace

namespace web
{
float pixelRatio() { return ratio; }
void  setPixelRatio(float value) { ratio = value; }

void ensureContext()
{
    if (program) return;

    EmscriptenWebGLContextAttributes attributes;
    emscripten_webgl_init_context_attributes(&attributes);
    attributes.majorVersion          = 2;
    attributes.alpha                 = false;
    attributes.depth                 = false;
    attributes.stencil               = false;
    attributes.antialias             = false;   // the desktop game doesn't use it either
    attributes.preserveDrawingBuffer = true;    // F12 screenshots read the last frame
    const auto context = emscripten_webgl_create_context("#canvas", &attributes);
    if (context <= 0)
    {
        std::cerr << "[WEB] This browser has no WebGL 2 support\n";
        std::abort();
    }
    emscripten_webgl_make_context_current(context);

    program = glCreateProgram();
    glAttachShader(program, compile(GL_VERTEX_SHADER, kVertexShader));
    glAttachShader(program, compile(GL_FRAGMENT_SHADER, kFragmentShader));
    glLinkProgram(program);
    glUseProgram(program);
    viewUniform = glGetUniformLocation(program, "uView");
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    constexpr GLsizei stride = sizeof(BatchVertex);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(BatchVertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, reinterpret_cast<void*>(offsetof(BatchVertex, r)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(BatchVertex, u)));

    // Something valid to have bound while drawing untextured shapes
    const std::uint8_t white[4] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
}

void flush()
{
    if (vertices.empty()) return;

    glBindTexture(GL_TEXTURE_2D, batchTexture ? batchTexture : whiteTexture);
    glBlendFuncSeparate(toGl(batchBlend.colorSrcFactor), toGl(batchBlend.colorDstFactor),
                        toGl(batchBlend.alphaSrcFactor), toGl(batchBlend.alphaDstFactor));
    glBlendEquationSeparate(toGl(batchBlend.colorEquation), toGl(batchBlend.alphaEquation));
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(BatchVertex)), vertices.data(),
                 GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint16_t)),
                 indices.data(), GL_STREAM_DRAW);
    glDrawElements(batchMode, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_SHORT, nullptr);

    vertices.clear();
    indices.clear();
    batchTexture = 0;
}
} // namespace web

namespace sf
{
void RenderTarget::initialize()
{
    web::ensureContext();
    m_defaultView       = View(FloatRect({0, 0}, Vector2f(getSize())));
    m_view              = m_defaultView;
    m_cache.viewChanged = true;
}

bool RenderTarget::setActive(bool) { return true; }
bool RenderTarget::isSrgb() const { return false; }

void RenderTarget::clear(Color color)
{
    web::flush();
    if (m_cache.viewChanged) applyCurrentView();
    glClearColor(color.r / 255.f, color.g / 255.f, color.b / 255.f, color.a / 255.f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void RenderTarget::setView(const View& view)
{
    m_view              = view;
    m_cache.viewChanged = true;
}

const View& RenderTarget::getView() const { return m_view; }
const View& RenderTarget::getDefaultView() const { return m_defaultView; }

IntRect RenderTarget::getViewport(const View& view) const
{
    const auto [width, height] = Vector2f(getSize());
    const FloatRect& viewport  = view.getViewport();
    return IntRect(Rect<long>({std::lround(width * viewport.position.x), std::lround(height * viewport.position.y)},
                              {std::lround(width * viewport.size.x), std::lround(height * viewport.size.y)}));
}

Vector2f RenderTarget::mapPixelToCoords(Vector2i point, const View& view) const
{
    const FloatRect viewport(getViewport(view));
    const Vector2f  inside = (Vector2f(point) - viewport.position).componentWiseDiv(viewport.size);
    return view.getInverseTransform().transformPoint({inside.x * 2.f - 1.f, 1.f - inside.y * 2.f});
}

void RenderTarget::applyCurrentView()
{
    web::flush();   // what is batched so far belongs to the previous view
    const IntRect viewport = getViewport(m_view);
    const float   scale    = web::pixelRatio();
    const int     top      = static_cast<int>(getSize().y) - (viewport.position.y + viewport.size.y);
    glViewport(static_cast<GLint>(std::lround(viewport.position.x * scale)), static_cast<GLint>(std::lround(top * scale)),
               static_cast<GLsizei>(std::lround(viewport.size.x * scale)),
               static_cast<GLsizei>(std::lround(viewport.size.y * scale)));
    glUniformMatrix4fv(viewUniform, 1, GL_FALSE, m_view.getTransform().getMatrix());
    m_cache.viewChanged = false;
}

void RenderTarget::draw(const Drawable& drawable, const RenderStates& states)
{
    drawable.draw(*this, states);
}

void RenderTarget::draw(const Vertex* source, std::size_t count, PrimitiveType type, const RenderStates& states)
{
    if (!source || count == 0) return;
    if (m_cache.viewChanged) applyCurrentView();

    GLenum mode = GL_TRIANGLES;
    if (type == PrimitiveType::Points) mode = GL_POINTS;
    if (type == PrimitiveType::Lines || type == PrimitiveType::LineStrip) mode = GL_LINES;

    const Texture* texture   = states.texture;
    const GLuint   textureId = texture ? texture->m_texture : 0;
    if (mode != batchMode || states.blendMode != batchBlend || vertices.size() + count > kMaxVertices ||
        (textureId && batchTexture && textureId != batchTexture))
        web::flush();
    batchMode  = mode;
    batchBlend = states.blendMode;
    if (textureId) batchTexture = textureId;

    // Texture coordinates: pixels -> 0..1, upside down for captured frames
    Vector2f uvScale(1.f, 1.f), uvOffset;
    if (texture)
    {
        if (states.coordinateType == CoordinateType::Pixels)
            uvScale = {1.f / static_cast<float>(texture->m_actualSize.x), 1.f / static_cast<float>(texture->m_actualSize.y)};
        if (texture->m_pixelsFlipped)
        {
            uvScale.y  = -uvScale.y;
            uvOffset.y = static_cast<float>(texture->m_size.y) / static_cast<float>(texture->m_actualSize.y);
        }
    }

    const auto first = static_cast<std::uint32_t>(vertices.size());
    for (std::size_t i = 0; i < count; ++i)
    {
        const Vertex&  vertex   = source[i];
        const Vector2f position = states.transform.transformPoint(vertex.position);
        BatchVertex    out{position.x, position.y, vertex.color.r, vertex.color.g, vertex.color.b, vertex.color.a,
                        kNoTexture, 0.f};
        if (textureId)
        {
            out.u = vertex.texCoords.x * uvScale.x + uvOffset.x;
            out.v = vertex.texCoords.y * uvScale.y + uvOffset.y;
        }
        vertices.push_back(out);
    }

    const auto index = [&](std::size_t i) { indices.push_back(static_cast<std::uint16_t>(first + i)); };
    switch (type)
    {
        case PrimitiveType::Points:
        case PrimitiveType::Lines:
        case PrimitiveType::Triangles:
            for (std::size_t i = 0; i < count; ++i) index(i);
            break;
        case PrimitiveType::LineStrip:
            for (std::size_t i = 1; i < count; ++i) { index(i - 1); index(i); }
            break;
        case PrimitiveType::TriangleStrip:
            for (std::size_t i = 2; i < count; ++i) { index(i - 2); index(i - 1); index(i); }
            break;
        case PrimitiveType::TriangleFan:
            for (std::size_t i = 2; i < count; ++i) { index(0); index(i - 1); index(i); }
            break;
    }
}
} // namespace sf
