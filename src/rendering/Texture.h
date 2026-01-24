#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>
#include <algorithm>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>

namespace ENGINE
{
	/*
		Texture filter mode for sampling.
		- Nearest: Crisp pixel edges (pixelated), no blurring. Ideal for low-res / pixel art.
		- Linear:  Smooth interpolation, can look blurry when upscaling low-res images.
	*/
	enum class TextureFilter
	{
		Nearest,  // Pixelated, sharp edges
		Linear    // Smooth, blurred when scaled
	};

	/*
		Texture class for loading and storing textures
	*/
	class Texture
	{
	public:
		Texture(const std::string& _path);
		Texture(glm::ivec2 _size);
		Texture(const Texture& _copy);
		Texture(const glm::vec4& color); // RGBA

		Texture& operator=(const Texture& _assign);
		~Texture();

		void size(glm::ivec2 _size);
		glm::ivec2 size() const;

		void load(const std::string& _path);
		void SetColor(const glm::vec4& _color);
		void UploadData(const unsigned char* data, int width, int height);
		void ClearData();  // Clear pixel data after upload to save memory (for fonts)

		TextureFilter GetFilter() const { return m_filter; }
		void SetFilter(TextureFilter _filter);

		GLuint id();

	private:
		void applyFilterParams();

		bool m_dirty;
		std::vector<unsigned char> m_data;
		glm::ivec2 m_size;
		GLuint m_id;
		TextureFilter m_filter;
	};
}

