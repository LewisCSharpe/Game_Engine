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
		- Nearest: Crisp pixel edges (pixelated), no blurring
		- Linear:  Smooth interpolation, blurry if low resolution
	*/
	enum class TextureFilter
	{
		Nearest,  // Pixelated, sharp edges
		Linear    // Smooth, blurred when scaled
	};

	/**
	 * @brief Texture class for loading and storing textures
	 */
	class Texture
	{
	public:
		/**
		 * @brief Construct texture from file path
		 */
		Texture(const std::string& _path);
		/**
		 * @brief Construct texture with size
		 */
		Texture(glm::ivec2 _size);
		/**
		 * @brief Copy constructor
		 */
		Texture(const Texture& _copy);
		/**
		 * @brief Construct texture from color
		 */
		Texture(const glm::vec4& color);

		/**
		 * @brief Assignment operator
		 */
		Texture& operator=(const Texture& _assign);
		~Texture();

		/**
		 * @brief Set texture size
		 */
		void size(glm::ivec2 _size);
		/**
		 * @brief Get texture size
		 */
		glm::ivec2 size() const;

		/**
		 * @brief Load texture from file
		 */
		void load(const std::string& _path);
		/**
		 * @brief Set texture color
		 */
		void SetColor(const glm::vec4& _color);
		/**
		 * @brief Upload texture data
		 */
		void UploadData(const unsigned char* data, int width, int height);
		/**
		 * @brief Clear pixel data after upload
		 */
		void ClearData();

		/**
		 * @brief Get texture filter
		 */
		TextureFilter GetFilter() const { return m_filter; }
		/**
		 * @brief Set texture filter
		 */
		void SetFilter(TextureFilter _filter);

		/**
		 * @brief Get OpenGL texture ID
		 */
		GLuint id();

	private:
		/**
		 * @brief Apply filter parameters
		 */
		void applyFilterParams();

		bool m_dirty;
		std::vector<unsigned char> m_data;
		glm::ivec2 m_size;
		GLuint m_id;
		TextureFilter m_filter;
	};
}

