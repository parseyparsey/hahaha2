/* #ifndef PLANE_H
#define PLANE_H

#include <iostream>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Plane 
{
public:

	Plane(const int PLANE_SIZE) {
		const int VERTEX_COUNT = PLANE_SIZE + 1;
		const float TILE_SIZE = 1.0f;

		for (int z = 0; z < VERTEX_COUNT; ++z) {
			for (int x = 0; x < VERTEX_COUNT; ++x) {
				float xPos = x * TILE_SIZE;
				float zPos = z * TILE_SIZE;

				Vertex vtx{};

				vtx.position =
					glm::vec3(xPos, 0.0f, zPos);

				vtx.normal =
					glm::vec3(0.0f, 1.0f, 0.0f);
				
				vtx.texCoords = glm::vec2(x, z);
				
				vtx.tangent = glm::vec3(0.0f);
				
				vtx.bitangent = glm::vec3(0.0f);

				vertices.push_back(vtx);
			}
		}

		//indices
		for (int z = 0; z < PLANE_SIZE; ++z) {
			for (int x = 0; x < PLANE_SIZE; ++x) {
				int start = z * VERTEX_COUNT + x;

				indices.push_back(start);
				indices.push_back(start + VERTEX_COUNT);
				indices.push_back(start + 1);

				indices.push_back(start + 1);
				indices.push_back(start + VERTEX_COUNT);
				indices.push_back(start + VERTEX_COUNT + 1);
			}
		}
	}

	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
};

#endif
*/

#ifndef PLANE_H
#define PLANE_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

class Plane {
public:
	Plane(const int PLANE_SIZE, const bool useGrid = true) {
		const float TILE_SIZE = 1.0f;
		const float PLANE_LENGTH = PLANE_SIZE * TILE_SIZE;

		if (useGrid) {
			// GRID MODE: Original implementation
			const int VERTEX_COUNT = PLANE_SIZE + 1;

			for (int z = 0; z < VERTEX_COUNT; ++z) {
				for (int x = 0; x < VERTEX_COUNT; ++x) {
					float xPos = x * TILE_SIZE;
					float zPos = z * TILE_SIZE;

					Vertex vtx{};

					vtx.position = glm::vec3(xPos, 0.0f, zPos);
					vtx.normal = glm::vec3(0.0f, 1.0f, 0.0f);
					vtx.texCoords = glm::vec2(x, z);
					vtx.tangent = glm::vec3(0.0f);
					vtx.bitangent = glm::vec3(0.0f);

					vertices.push_back(vtx);
				}
			}

			// Grid indices
			for (int z = 0; z < PLANE_SIZE; ++z) {
				for (int x = 0; x < PLANE_SIZE; ++x) {
					int start = z * VERTEX_COUNT + x;

					indices.push_back(start);
					indices.push_back(start + VERTEX_COUNT);
					indices.push_back(start + 1);

					indices.push_back(start + 1);
					indices.push_back(start + VERTEX_COUNT);
					indices.push_back(start + VERTEX_COUNT + 1);
				}
			}
		} else {
			// SIMPLE MODE: Only 2 triangles (4 vertices)
			Vertex v0{}, v1{}, v2{}, v3{};

			v0.position = glm::vec3(0.0f, 0.0f, 0.0f);
			v1.position = glm::vec3(PLANE_LENGTH, 0.0f, 0.0f);
			v2.position = glm::vec3(0.0f, 0.0f, PLANE_LENGTH);
			v3.position = glm::vec3(PLANE_LENGTH, 0.0f, PLANE_LENGTH);

			v0.normal = v1.normal = v2.normal = v3.normal =
				glm::vec3(0.0f, 1.0f, 0.0f);

			v0.texCoords = glm::vec2(0.0f, 0.0f);
			v1.texCoords = glm::vec2(PLANE_SIZE, 0.0f);
			v2.texCoords = glm::vec2(0.0f, PLANE_SIZE);
			v3.texCoords = glm::vec2(PLANE_SIZE, PLANE_SIZE);

			v0.tangent = v1.tangent = v2.tangent = v3.tangent = glm::vec3(0.0f);
			v0.bitangent = v1.bitangent = v2.bitangent = v3.bitangent =
				glm::vec3(0.0f);

			vertices = {v0, v1, v2, v3};

			indices = {0, 2, 1, 1, 2, 3};
		}
	}

	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
};

#endif
