#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include <glm/glm.hpp>

namespace ENGINE
{
    class Texture;

    /**
     * @brief Character information for font rendering
     */
    struct Character
    {
        std::shared_ptr<Texture> texture;  // Texture containing the character glyph
        glm::ivec2 size;                   // Size of the character
        glm::ivec2 bearing;                // Offset from baseline to left/top of glyph
        unsigned int advance;              // Offset to advance to next glyph (in 1/64 pixels)
    };

    /**
     * @brief Font class for loading and rendering TrueType fonts
     */
    class Font
    {
    public:
        Font();
        ~Font();

        /**
         * @brief Load a font from a TTF file
         * @param fontPath Path to the TTF font file
         * @param fontSize Font size in pixels
         * @return true if loaded successfully, false otherwise
         */
        bool Load(const std::string& fontPath, unsigned int fontSize = 48);

        /**
         * @brief Load a font from cached font data (faster, no file I/O)
         * @param fontPath Path to the font file (for reference)
         * @param fontData Cached font file data
         * @param fontSize Font size in pixels
         * @return true if loaded successfully, false otherwise
         */
        bool LoadFromData(const std::string& fontPath, const std::vector<unsigned char>& fontData, unsigned int fontSize);

        /**
         * @brief Get a character's glyph information
         * @param c Character to get
         * @return Pointer to Character struct, or nullptr if not found
         */
        const Character* GetCharacter(char c) const;

        /**
         * @brief Get the font size
         */
        unsigned int GetFontSize() const { return m_fontSize; }

        /**
         * @brief Check if font is loaded
         */
        bool IsLoaded() const { return m_loaded; }

        /**
         * @brief Get text width in pixels
         * @param text Text to measure
         * @param scale Text scale factor
         */
        float GetTextWidth(const std::string& text, float scale = 1.0f) const;

        /**
         * @brief Get text height in pixels (returns font size * scale)
         */
        float GetTextHeight(float scale = 1.0f) const;

        /**
         * @brief Get font ascent (distance from baseline to top)
         */
        int GetAscent() const { return m_ascender; }

        /**
         * @brief Get font descent (distance from baseline to bottom, typically negative)
         */
        int GetDescent() const { return m_descender; }

    private:
        void LoadCharacters();
        void LoadCharacter(unsigned char c);

        std::string m_fontPath;
        unsigned int m_fontSize;
        bool m_loaded;
        
        // Font data loaded from file
        std::vector<unsigned char> m_fontData;
        
        // Character glyph cache
        std::unordered_map<char, Character> m_characters;
        
        // Font metrics
        int m_ascender;
        int m_descender;
        int m_lineHeight;
    };
}
