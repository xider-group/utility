/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <utility/graphic/color.hpp>
#include <utility/graphic/mesh.hpp>
#include <utility/graphic/pose.hpp>
#include <utility/graphic/renderable.hpp>
#include <utility/graphic/vertex.hpp>

namespace utility::testing
{

	/**
	 * @brief Configurable Renderable helper for engine contract tests.
	 *
	 * Unlike the concrete utility::graphic::Primitive, this helper allows
	 * invalid renderables (empty mesh list, null mesh entries, meshes without
	 * vertices) and arbitrary material names so that the object rules of the
	 * engine contract can be exercised.
	 */
	class TestRenderable: public utility::graphic::Renderable
	{
		private:
		std::string _materialName;

		public:
		/**
		 * @brief Construct a renderable from a mesh list and material name.
		 * @param meshes Meshes to expose through getMeshes().
		 * @param materialName Material name returned by getMaterialName().
		 */
		explicit TestRenderable(
			std::vector<std::shared_ptr<utility::graphic::Mesh>> meshes = {},
			const std::string &materialName = "default")
			: utility::graphic::Renderable(utility::graphic::PoseF(),
										   utility::graphic::Color32Bit())
			, _materialName(materialName)
		{
			_meshes = std::move(meshes);
		}

		/**
		 * @brief Replace the mesh list after construction.
		 * @param meshes New mesh list.
		 * @return Reference to this renderable for chaining.
		 */
		TestRenderable &
			setMeshes(std::vector<std::shared_ptr<utility::graphic::Mesh>>
						  meshes) noexcept
		{
			_meshes = std::move(meshes);
			return *this;
		}

		/**
		 * @brief Replace the material name after construction.
		 * @param materialName New material name.
		 * @return Reference to this renderable for chaining.
		 */
		TestRenderable &
			setMaterialName(const std::string &materialName) noexcept
		{
			_materialName = materialName;
			return *this;
		}

		/**
		 * @brief Get the renderable type.
		 * @return RenderableType::Mesh.
		 */
		utility::graphic::Renderable::RenderableType
			getRenderableType(void) const override
		{
			return RenderableType::Mesh;
		}

		/**
		 * @brief Get the configured material name.
		 * @return Material name.
		 */
		std::string getMaterialName(void) const override
		{
			return _materialName;
		}

		/**
		 * @brief Build a mesh with the requested number of default vertices.
		 * @param vertexCount Number of vertices to add (0 gives an invalid
		 * zero-vertex mesh).
		 * @return Shared pointer to the new mesh.
		 */
		static std::shared_ptr<utility::graphic::Mesh>
			makeMesh(std::size_t vertexCount)
		{
			std::vector<utility::graphic::VertexF> vertices(vertexCount);
			std::vector<std::uint32_t> indices;

			for (std::uint32_t i = 0; i < vertexCount; ++i) {
				indices.push_back(i);
			}

			return std::make_shared<utility::graphic::Mesh>(vertices, indices);
		}

		/**
		 * @brief Build a valid renderable with one mesh holding one vertex.
		 * @param materialName Material name to report.
		 * @return Shared pointer to the new renderable.
		 */
		static std::shared_ptr<TestRenderable>
			makeValid(const std::string &materialName = "default")
		{
			return std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					makeMesh(1) },
				materialName);
		}
	};

}	 // namespace utility::testing
