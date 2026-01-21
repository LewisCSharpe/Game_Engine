#include "Font.h"
#include "Texture.h"
#include "ResourceManager.h"
#include <fstream>
#include <iostream>
#include <algorithm>

// Include stb_truetype - this should be in external/include/stb_truetype/stb_truetype.h
// If not available, download it from https://github.com/nothings/stb/blob/master/stb_truetype.h
// Place it in: external/include/stb_truetype/stb_truetype.h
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
        // Textures are managed by shared_ptr, so no manual cleanup needed
        m_characters.clear();
        // Clear font data to free memory
        m_fontData.clear();
        m_fontData.shrink_to_fit();
    }

    bool Font::Load(const std::string& fontPath, unsigned int fontSize)
    {
        m_fontSize = fontSize;
        m_loaded = false;
        m_characters.clear();

        // Resolve font path using ResourceManager
        auto& resourceManager = ResourceManager::GetInstance();
        std::string resolvedPath = resourceManager.ResolvePath(fontPath);
        m_fontPath = resolvedPath;

        // Read font file into memory
        std::ifstream file(resolvedPath, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            std::cerr << "Font::Load: Failed to open font file: " << fontPath << " (resolved: " << resolvedPath << ")" << std::endl;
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

        // Parse font info using stb_truetype
        stbtt_fontinfo fontInfo;
        if (!stbtt_InitFont(&fontInfo, m_fontData.data(), stbtt_GetFontOffsetForIndex(m_fontData.data(), 0)))
        {
            std::cerr << "Font::Load: Failed to initialize font: " << fontPath << std::endl;
            return false;
        }

        // Get font metrics
        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&fontInfo, &ascent, &descent, &lineGap);
        float scale = stbtt_ScaleForPixelHeight(&fontInfo, static_cast<float>(m_fontSize));
        
        m_ascender = static_cast<int>(ascent * scale);
        m_descender = static_cast<int>(descent * scale);
        m_lineHeight = static_cast<int>((ascent - descent + lineGap) * scale);

        // Load ASCII characters (32-126 covers most printable characters)
        LoadCharacters();

        // Clear font data after loading characters to free memory
        // The font data is cached in ResourceManager, so we don't need to keep a copy
        m_fontData.clear();
        m_fontData.shrink_to_fit();  // Release memory back to system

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

        // Use provided font data (no file I/O needed)
        m_fontData = fontData;

        if (m_fontData.empty())
        {
            std::cerr << "Font::LoadFromData: Font data is empty: " << fontPath << std::endl;
            return false;
        }

        // Parse font info using stb_truetype
        stbtt_fontinfo fontInfo;
        if (!stbtt_InitFont(&fontInfo, m_fontData.data(), stbtt_GetFontOffsetForIndex(m_fontData.data(), 0)))
        {
            std::cerr << "Font::LoadFromData: Failed to initialize font: " << fontPath << std::endl;
            return false;
        }

        // Get font metrics
        int ascent, descent, lineGap;
        stbtt_GetFontVMetrics(&fontInfo, &ascent, &descent, &lineGap);
        float scale = stbtt_ScaleForPixelHeight(&fontInfo, static_cast<float>(m_fontSize));
        
        m_ascender = static_cast<int>(ascent * scale);
        m_descender = static_cast<int>(descent * scale);
        m_lineHeight = static_cast<int>((ascent - descent + lineGap) * scale);

        // Load ASCII characters (32-126 covers most printable characters)
        // This generates textures on-demand
        LoadCharacters();

        // Clear font data after loading characters to free memory
        // The font data is cached in ResourceManager, so we don't need to keep a copy
        m_fontData.clear();
        m_fontData.shrink_to_fit();  // Release memory back to system

        m_loaded = true;
        std::cout << "Font textures generated from cached data: " << fontPath << " (Size: " << m_fontSize << "px)" << std::endl;
        return true;
    }

    void Font::LoadCharacters()
    {
        // Load ASCII characters (32-126 covers most printable characters)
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

        // Get character metrics first
        int advanceWidth, leftSideBearing;
        stbtt_GetCodepointHMetrics(&fontInfo, c, &advanceWidth, &leftSideBearing);

        // Get glyph bitmap
        int width, height, xoff, yoff;
        unsigned char* bitmap = stbtt_GetCodepointBitmap(&fontInfo, 0, scale, c, &width, &height, &xoff, &yoff);

        Character character;
        
        if (!bitmap || width == 0 || height == 0)
        {
            // Character doesn't exist or has no bitmap (like space)
            character.size = glm::ivec2(0, 0);
            character.bearing = glm::ivec2(0, 0);
            character.advance = static_cast<unsigned int>(advanceWidth * scale);
            
            // Create empty transparent texture
            character.texture = std::make_shared<Texture>(glm::ivec2(1, 1));
            character.texture->SetColor(glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));
            
            m_characters[c] = character;
            return;
        }

        // Convert bitmap to RGBA (stb_truetype outputs grayscale)
        // Add 2-pixel padding around each glyph to prevent edge artifacts when filtering
        int padding = 1;
        int paddedWidth = width + padding * 2;
        int paddedHeight = height + padding * 2;
        std::vector<unsigned char> rgbaData(paddedWidth * paddedHeight * 4, 0); // Initialize to transparent
        
        // Copy bitmap data with padding, flipping vertically
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                int srcIdx = y * width + x;
                // Flip vertically and add padding offset
                int dstY = (height - 1 - y) + padding;
                int dstX = x + padding;
                int dstIdx = dstY * paddedWidth + dstX;
                
                rgbaData[dstIdx * 4 + 0] = 255; // R
                rgbaData[dstIdx * 4 + 1] = 255; // G
                rgbaData[dstIdx * 4 + 2] = 255; // B
                rgbaData[dstIdx * 4 + 3] = bitmap[srcIdx]; // A (use grayscale value as alpha)
            }
        }

        // Update size to include padding
        width = paddedWidth;
        height = paddedHeight;
        
        // Adjust bearing to account for padding
        xoff -= padding;
        yoff -= padding;

        // Create texture with proper settings for font rendering
        character.texture = std::make_shared<Texture>(glm::ivec2(width, height));
        character.texture->UploadData(rgbaData.data(), width, height);
        
        // Force texture creation first (this uploads data to GPU)
        GLuint texId = character.texture->id();
        
        // Clear texture pixel data after upload to save memory
        // The texture data is now on the GPU, so we don't need to keep it in RAM
        character.texture->ClearData();
        
        // Clear local bitmap data after uploading to GPU to save memory
        rgbaData.clear();
        rgbaData.shrink_to_fit();
        
        // Override texture parameters for font rendering to prevent artifacts
        glBindTexture(GL_TEXTURE_2D, texId);
        // Use linear filtering for smooth text (no mipmaps to avoid edge artifacts)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // Clamp to edge to prevent edge artifacts from filtering outside glyph bounds
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // Clear any mipmaps that might have been generated
        // Note: We can't actually delete mipmaps, but we can ensure they're not used
        glBindTexture(GL_TEXTURE_2D, 0);

        // Set character metrics
        // xoff is the horizontal offset from current position to left edge of bitmap
        // yoff is the vertical offset from baseline to top of bitmap (positive = above baseline)
        character.size = glm::ivec2(width, height);
        character.bearing = glm::ivec2(xoff, yoff);
        // Store advance in pixels (already scaled)
        character.advance = static_cast<unsigned int>(advanceWidth * scale);

        m_characters[c] = character;

        // Free the bitmap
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
                // Advance is already in pixels, just apply render scale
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
