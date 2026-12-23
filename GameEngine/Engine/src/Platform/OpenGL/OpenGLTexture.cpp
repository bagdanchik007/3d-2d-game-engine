#include "Engine/Platform/OpenGL/OpenGLTexture.h"
#include <glad/gl.h>
#include <stb_image/stb_image.h>
#include <stdexcept>

namespace Engine
{
    namespace
    {
        // Preserve the caller's texture binding and pixel unpack alignment.
        class TextureBinding
        {
        public:
            explicit TextureBinding(GLuint texture)
            {
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &m_Previous);
                glBindTexture(GL_TEXTURE_2D, texture);
            }
            ~TextureBinding() { glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(m_Previous)); }
        private:
            GLint m_Previous = 0;
        };

        void SetTextureParameters()
        {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }

        void UploadPixels(GLint internalFormat, GLsizei width, GLsizei height, GLenum format, const void* data)
        {
            GLint alignment = 4;
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
        }
    }

    OpenGLTexture2D::OpenGLTexture2D(uint32_t width, uint32_t height)
        : m_Width(width), m_Height(height), m_InternalFormat(GL_RGBA8), m_DataFormat(GL_RGBA)
    {
        glGenTextures(1, &m_RendererID);
        TextureBinding binding(m_RendererID);
        UploadPixels(static_cast<GLint>(m_InternalFormat), static_cast<GLsizei>(width), static_cast<GLsizei>(height), m_DataFormat, nullptr);
        SetTextureParameters();
    }

    OpenGLTexture2D::OpenGLTexture2D(const std::string& path)
        : m_Path(path), m_Width(0), m_Height(0)
    {
        int width = 0, height = 0, channels = 0;
        stbi_set_flip_vertically_on_load(1);
        stbi_uc* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
        if (!data) throw std::runtime_error("Failed to load texture: " + path);
        if (channels != 3 && channels != 4)
        {
            stbi_image_free(data);
            throw std::runtime_error("Unsupported texture channel count: " + path);
        }
        m_Width = static_cast<uint32_t>(width);
        m_Height = static_cast<uint32_t>(height);
        m_InternalFormat = channels == 4 ? GL_RGBA8 : GL_RGB8;
        m_DataFormat = channels == 4 ? GL_RGBA : GL_RGB;
        glGenTextures(1, &m_RendererID);
        {
            TextureBinding binding(m_RendererID);
            UploadPixels(static_cast<GLint>(m_InternalFormat), width, height, m_DataFormat, data);
            SetTextureParameters();
        }
        stbi_image_free(data);
    }

    OpenGLTexture2D::~OpenGLTexture2D() { glDeleteTextures(1, &m_RendererID); }

    void OpenGLTexture2D::SetData(void* data, uint32_t size)
    {
        const uint32_t bytesPerPixel = m_DataFormat == GL_RGBA ? 4u : 3u;
        if (size != m_Width * m_Height * bytesPerPixel)
            throw std::invalid_argument("Texture data size does not match");
        TextureBinding binding(m_RendererID);
        GLint alignment = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(m_Width), static_cast<GLsizei>(m_Height),
            m_DataFormat, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    }

    void OpenGLTexture2D::Bind(uint32_t slot) const
    {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);
    }

    std::shared_ptr<Texture2D> Texture2D::Create(uint32_t width, uint32_t height)
    {
        return std::make_shared<OpenGLTexture2D>(width, height);
    }
    std::shared_ptr<Texture2D> Texture2D::Create(const std::string& path)
    {
        return std::make_shared<OpenGLTexture2D>(path);
    }
}