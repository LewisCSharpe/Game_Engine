#include "Font.h"
#include "Texture.h"
#include "ResourceManager.h"
#include <fstream>
#include <iostream>
#include <algorithm>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype/stb_truetype.h>

namespace ENGINE
{
    Font::Font()
        : m_fontSize(48)
        , m_loaded(false)
        , m_ascender(0)
        , m_descender(0)
        , m_lineHeight(0)
    {
    }

    Font::~Font()
    {
        // Textures are managed by shared_ptr so no manual cleanup needed
        m_characters.clear();

        // clear font data to free memory
        m_fontData.clear();
        m_fontData.shrink_to_fit();
    }

    bool Font::Load(const std::string& fontPath, unsigned int fontSize)
    {
        m_fontSize = fontSize;
        m_loaded = false;
        m_characters.clear();

        auto& resourceManager = ResourceManager::GetInstance();
        std::string resolvedPath = resourceManager.ResolvePath(fontPath);
        m_fontPath = resolvedPath;

        // Read font file into memory
        std::ifstream file(resolvedPath, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            std::cerr << "Font::Load: Failed to open font file: " << fontPath << " (path : " << resolvedPath << ")" << std::endl;
            return false;
        }

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        m_fontData.resize(size);
        if (!file.read(reinterpret_cast<char*>(m_fontData.data()), size))
        {
            std::cerr << "Font::Load: Failed to read font file: " << fontPath << std::endl;
            return false;
        }

        // parse font info using stb_truetype
        stbtt_fontinfo fontInfo;
        if (!stbtt_InitFont(&fontInfo, m_fontData.data(), stbtt_GetFontOffsetForIndex(m_fontData.data(), 0)))
        {
            std::cerr << "Font::Load: Failed to initialize font: " << fontPath << std::endl;
            return false;
        }

        // font metrics
        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&fontInfo, &ascent, &descent, &lineGap);
        float scale = stbtt_ScaleForPixelHeight(&fontInfo, static_cast<float>(m_fontSize));
        
        m_ascender = static_cast<int>(ascent * scale);
        m_descender = static_cast<int>(descent * scale);
        m_lineHeight = static_cast<int>((ascent - descent + lineGap) * scale);

        // Load ASCII characters
        LoadCharacters();

        // clear font data after loading characters to free memory
        // the font data is cached in ResourceManager 
        m_fontData.clear();
        m_fontData.shrink_to_fit();  // release memory back to system

        m_loaded = true;
        std::cout << "Font loaded: " << fontPath << " (Size: " << m_fontSize << "px)" << std::endl;
        return true;
    }

    bool Font::LoadFromData(const std::string& fontPath, const std::vector<unsigned char>& fontData, unsigned int fontSize)
    {
        m_fontSize = fontSize;
        m_loaded = false;
        m_characters.clear();
        m_fontPath = fontPath;

        m_fontData = fontData;

        if (m_fontData.empty())
        {
            std::cerr << "Font::LoadFromData: Font data is empty: " << fontPath << std::endl;
            return false;
        }

        stbtt_fontinfo fontInfo;
        if (!stbtt_InitFont(&fontInfo, m_fontData.data(), stbtt_GetFontOffsetForIndex(m_fontData.data(), 0)))
        {
            std::cerr << "Font::LoadFromData: Failed to initialize font: " << fontPath << std::endl;
            return false;
        }

        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&fontInfo, &ascent, &descent, &lineGap);
        float scale = stbtt_ScaleForPixelHeight(&fontInfo, static_cast<float>(m_fontSize));
        
        m_ascender = static_cast<int>(ascent * scale);
        m_descender = static_cast<int>(descent * scale);
        m_lineHeight = static_cast<int>((ascent - descent + lineGap) * scale);

        LoadCharacters();

        m_fontData.clear();
        m_fontData.shrink_to_fit();

        m_loaded = true;
        std::cout << "Font textures generated from cached data: " << fontPath << " (Size: " << m_fontSize << "px)" << std::endl;
        return true;
    }

    void Font::LoadCharacters()
    {
        for (unsigned char c = 32; c < 127; ++c)
        {
            LoadCharacter(c);
        }
    }

    void Font::LoadCharacter(unsigned char c)
    {
        stbtt_fontinfo fontInfo;
        if (!stbtt_InitFont(&fontInfo, m_fontData.data(), stbtt_GetFontOffsetForIndex(m_fontData.data(), 0)))
        {
            return;
        }

        float scale = stbtt_ScaleForPixelHeight(&fontInfo, static_cast<float>(m_fontSize));

        int advanceWidth, leftSideBearing;
        stbtt_GetCodepointHMetrics(&fontInfo, c, &advanceWidth, &leftSideBearing);

        int width, height, xoff, yoff;
        unsigned char* bitmap = stbtt_GetCodepointBitmap(&fontInfo, 0, scale, c, &width, &height, &xoff, &yoff);

        Character character;
        
        if (!bitmap || width == 0 || height == 0)
        {
            // Character doesn't exist or has no bitmap e.g space " "
            character.size = glm::ivec2(0, 0);
            character.bearing = glm::ivec2(0, 0);
            character.advance = static_cast<unsigned int>(advanceWidth * scale);
            
            // Create empty transparent texture
            character.texture = std::make_shared<Texture>(glm::ivec2(1, 1));
            character.texture->SetColor(glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));
            
            m_characters[c] = character;
            return;
        }

        // add 2 pixel padding around each to prevent edge artifacats
        int padding = 1;
        int paddedWidth = width + padding * 2;
        int paddedHeight = height + padding * 2;
        std::vector<unsigned char> rgbaData(paddedWidth * paddedHeight * 4, 0); // init to transparent
        
        // copy bitmap data with paddding, flipping vertically
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                int srcIdx = y * width + x;
                // fip vertically and add padding offset
                int dstY = (height - 1 - y) + padding;
                int dstX = x + padding;
                int dstIdx = dstY * paddedWidth + dstX;
                
                rgbaData[dstIdx * 4 + 0] = 255; // R
                rgbaData[dstIdx * 4 + 1] = 255; // G
                rgbaData[dstIdx * 4 + 2] = 255; // B
                rgbaData[dstIdx * 4 + 3] = bitmap[srcIdx]; // A ,using greyscale value
            }
        }

        // update size to include padding
        width = paddedWidth;
        height = paddedHeight;
        
        // Adjust bearing to account for padding
        xoff -= padding;
        yoff -= padding;

        // Create texture with proper settings for font rendering
        character.texture = std::make_shared<Texture>(glm::ivec2(width, height));
        character.texture->UploadData(rgbaData.data(), width, height);
        
        GLuint texId = character.texture->id();
        
        // clear texture pixel data after upload to gpu
        character.texture->ClearData();
        rgbaData.clear();
        rgbaData.shrink_to_fit();
        
        // setup render to use linear filtering and edge clamping to avoid edge character arfacts
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        // xoff : horizontal offset from current position to left edge 
        // yoff : is the vertical offset from baseline to top 
        character.size = glm::ivec2(width, height);
        character.bearing = glm::ivec2(xoff, yoff);
        character.advance = static_cast<unsigned int>(advanceWidth * scale);

        m_characters[c] = character;

        stbtt_FreeBitmap(bitmap, nullptr);
    }

    const Character* Font::GetCharacter(char c) const
    {
        auto it = m_characters.find(c);
        if (it != m_characters.end())
        {
            return &it->second;
        }
        return nullptr;
    }

    float Font::GetTextWidth(const std::string& text, float scale) const
    {
        float width = 0.0f;
        for (size_t i = 0; i < text.length(); ++i)
        {
            const Character* ch = GetCharacter(text[i]);
            if (ch)
            {
                // spacing is allready done, just apply render scale
                width += ch->advance * scale;
            }
        }
        return width;
    }

    float Font::GetTextHeight(float scale) const
    {
        return m_lineHeight * scale;
    }
}
