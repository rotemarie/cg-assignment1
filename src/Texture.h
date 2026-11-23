#pragma once

#include <Debugger.h>

#include <iostream>
#include <string>

class Texture
{
    private:
        unsigned int m_RendererID;
        std::string m_Filepath;
        unsigned char* m_LocalBuffer;
        int m_Width, m_Height, m_Components;
    public:
        Texture(const std::string& filepath);
        ~Texture();

        void Bind(unsigned int slot = 0) const;
        void Unbind() const;

        /* Replaces this texture's pixel data in place (must match the original width/height, RGBA).
           Input is expected in standard top-down row order; it's flipped internally to match
           the bottom-up convention used when the texture was first loaded from a file. */
        void Update(const unsigned char* rgba);

        inline int GetWidth() const { return m_Width; }
        inline int GetHeight() const { return m_Height; }
};