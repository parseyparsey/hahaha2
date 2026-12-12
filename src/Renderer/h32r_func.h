#ifndef H32R_FUNC_H
#define H32R_FUNC_H

#include <stb_image.h>

namespace h32rf {
	inline unsigned int loadCubemap(std::vector<std::string> faces) {
		unsigned int cubemapID;
		glGenTextures(1, &cubemapID);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapID);

		/*
		__HDR DEBUG NOTE__
		SWITCH GAMMA CORRECTION ON FOR DIFFUSE/ALBEDO TEXTURES
		EVERYTHING ELSE STAYS OFF!!!
		*/

		int width, height, nrChannels;
		for (unsigned int i = 0; i < faces.size(); i++) {
			unsigned char *data =
				stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);

			GLenum cmformat = GL_RGB;
			if (nrChannels == 1)
				cmformat = GL_RED;
			else if (nrChannels == 3)
				cmformat = GL_RGB;
			else if (nrChannels == 4)
				cmformat = GL_RGBA;

			if (data) {
				// glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB,
				//              width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

				if (nrChannels == 3)
					glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB,
								 width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
				else if (nrChannels == 4)
					glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
								 GL_SRGB_ALPHA, width, height, 0, GL_RGBA,
								 GL_UNSIGNED_BYTE, data);

				stbi_image_free(data);
			} else {
				std::cout << "Cubemap failed to load at path: " << faces[i]
						  << std::endl;
				stbi_image_free(data);
			}
		}

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

		return cubemapID;
	}

	static std::vector<Vertex> makeSkyboxVertices() {
		static const float p[] = {
			-1, 1,	-1, -1, -1, -1, 1,	-1, -1, 1,	-1, -1, 1,	1,	-1, -1,
			1,	-1, -1, -1, 1,	-1, -1, -1, -1, 1,	-1, -1, 1,	-1, -1, 1,
			1,	-1, -1, 1,	1,	-1, -1, 1,	-1, 1,	1,	1,	1,	1,	1,	1,
			1,	1,	-1, 1,	-1, -1, -1, -1, 1,	-1, 1,	1,	1,	1,	1,	1,
			1,	1,	1,	-1, 1,	-1, -1, 1,	-1, 1,	-1, 1,	1,	-1, 1,	1,
			1,	1,	1,	1,	-1, 1,	1,	-1, 1,	-1, -1, -1, -1, -1, -1, 1,
			1,	-1, -1, 1,	-1, -1, -1, -1, 1,	1,	-1, 1};
		std::vector<Vertex> v(36);
		for (int i = 0; i < 36; i++)
			v[i].position = glm::vec3(p[i * 3], p[i * 3 + 1], p[i * 3 + 2]);
		return v;
	}

	inline std::vector<Vertex> makeCubeVertices() {
		// position, normal, texcoord — tangent/bitangent zeroed (unused without
		// normal mapping)
		float raw[] = {// positions          // normals           // texcoords
					   -0.5f, -0.5f, -0.5f, 0.0f,  0.0f,  -1.0f, 0.0f, 0.0f,
					   0.5f,  -0.5f, -0.5f, 0.0f,  0.0f,  -1.0f, 1.0f, 0.0f,
					   0.5f,  0.5f,	 -0.5f, 0.0f,  0.0f,  -1.0f, 1.0f, 1.0f,
					   0.5f,  0.5f,	 -0.5f, 0.0f,  0.0f,  -1.0f, 1.0f, 1.0f,
					   -0.5f, 0.5f,	 -0.5f, 0.0f,  0.0f,  -1.0f, 0.0f, 1.0f,
					   -0.5f, -0.5f, -0.5f, 0.0f,  0.0f,  -1.0f, 0.0f, 0.0f,

					   -0.5f, -0.5f, 0.5f,	0.0f,  0.0f,  1.0f,	 0.0f, 0.0f,
					   0.5f,  -0.5f, 0.5f,	0.0f,  0.0f,  1.0f,	 1.0f, 0.0f,
					   0.5f,  0.5f,	 0.5f,	0.0f,  0.0f,  1.0f,	 1.0f, 1.0f,
					   0.5f,  0.5f,	 0.5f,	0.0f,  0.0f,  1.0f,	 1.0f, 1.0f,
					   -0.5f, 0.5f,	 0.5f,	0.0f,  0.0f,  1.0f,	 0.0f, 1.0f,
					   -0.5f, -0.5f, 0.5f,	0.0f,  0.0f,  1.0f,	 0.0f, 0.0f,

					   -0.5f, 0.5f,	 0.5f,	-1.0f, 0.0f,  0.0f,	 1.0f, 0.0f,
					   -0.5f, 0.5f,	 -0.5f, -1.0f, 0.0f,  0.0f,	 1.0f, 1.0f,
					   -0.5f, -0.5f, -0.5f, -1.0f, 0.0f,  0.0f,	 0.0f, 1.0f,
					   -0.5f, -0.5f, -0.5f, -1.0f, 0.0f,  0.0f,	 0.0f, 1.0f,
					   -0.5f, -0.5f, 0.5f,	-1.0f, 0.0f,  0.0f,	 0.0f, 0.0f,
					   -0.5f, 0.5f,	 0.5f,	-1.0f, 0.0f,  0.0f,	 1.0f, 0.0f,

					   0.5f,  0.5f,	 0.5f,	1.0f,  0.0f,  0.0f,	 1.0f, 0.0f,
					   0.5f,  0.5f,	 -0.5f, 1.0f,  0.0f,  0.0f,	 1.0f, 1.0f,
					   0.5f,  -0.5f, -0.5f, 1.0f,  0.0f,  0.0f,	 0.0f, 1.0f,
					   0.5f,  -0.5f, -0.5f, 1.0f,  0.0f,  0.0f,	 0.0f, 1.0f,
					   0.5f,  -0.5f, 0.5f,	1.0f,  0.0f,  0.0f,	 0.0f, 0.0f,
					   0.5f,  0.5f,	 0.5f,	1.0f,  0.0f,  0.0f,	 1.0f, 0.0f,

					   -0.5f, -0.5f, -0.5f, 0.0f,  -1.0f, 0.0f,	 0.0f, 1.0f,
					   0.5f,  -0.5f, -0.5f, 0.0f,  -1.0f, 0.0f,	 1.0f, 1.0f,
					   0.5f,  -0.5f, 0.5f,	0.0f,  -1.0f, 0.0f,	 1.0f, 0.0f,
					   0.5f,  -0.5f, 0.5f,	0.0f,  -1.0f, 0.0f,	 1.0f, 0.0f,
					   -0.5f, -0.5f, 0.5f,	0.0f,  -1.0f, 0.0f,	 0.0f, 0.0f,
					   -0.5f, -0.5f, -0.5f, 0.0f,  -1.0f, 0.0f,	 0.0f, 1.0f,

					   -0.5f, 0.5f,	 -0.5f, 0.0f,  1.0f,  0.0f,	 0.0f, 1.0f,
					   0.5f,  0.5f,	 -0.5f, 0.0f,  1.0f,  0.0f,	 1.0f, 1.0f,
					   0.5f,  0.5f,	 0.5f,	0.0f,  1.0f,  0.0f,	 1.0f, 0.0f,
					   0.5f,  0.5f,	 0.5f,	0.0f,  1.0f,  0.0f,	 1.0f, 0.0f,
					   -0.5f, 0.5f,	 0.5f,	0.0f,  1.0f,  0.0f,	 0.0f, 0.0f,
					   -0.5f, 0.5f,	 -0.5f, 0.0f,  1.0f,  0.0f,	 0.0f, 1.0f};

		std::vector<Vertex> verts;
		for (int i = 0; i < 36; i++) {
			Vertex v{};
			v.position =
				glm::vec3(raw[i * 8 + 0], raw[i * 8 + 1], raw[i * 8 + 2]);
			v.normal =
				glm::vec3(raw[i * 8 + 3], raw[i * 8 + 4], raw[i * 8 + 5]);
			v.texCoords = glm::vec2(raw[i * 8 + 6], raw[i * 8 + 7]);
			v.tangent = glm::vec3(0.0f);
			v.bitangent = glm::vec3(0.0f);
			verts.push_back(v);
		}
		return verts;
	}

	inline bool isPL(const std::string &str) {
		size_t pos = str.find("pl");

		if (pos != std::string::npos) {
			if (pos + 2 < str.length()) {
				return std::isdigit(str[pos + 2]);
			}
		}
		return false;
	}

	inline void computeTangents(std::vector<Vertex> &v,
								const std::vector<unsigned int> &idx = {}) {
		for (auto &x : v)
			x.tangent = x.bitangent = glm::vec3(0.0f);

		size_t tris = (idx.empty() ? v.size() : idx.size()) / 3;
		for (size_t t = 0; t < tris; t++) {
			unsigned a = idx.empty() ? unsigned(t * 3) : idx[t * 3];
			unsigned b = idx.empty() ? unsigned(t * 3 + 1) : idx[t * 3 + 1];
			unsigned c = idx.empty() ? unsigned(t * 3 + 2) : idx[t * 3 + 2];

			glm::vec3 e1 = v[b].position - v[a].position;
			glm::vec3 e2 = v[c].position - v[a].position;
			glm::vec2 d1 = v[b].texCoords - v[a].texCoords;
			glm::vec2 d2 = v[c].texCoords - v[a].texCoords;

			float det = d1.x * d2.y - d2.x * d1.y;
			if (std::abs(det) < 1e-8f)
				continue; // degenerate UVs
			float r = 1.0f / det;
			glm::vec3 T = r * (e1 * d2.y - e2 * d1.y);
			glm::vec3 B = r * (e2 * d1.x - e1 * d2.x);

			for (unsigned i : {a, b, c}) {
				v[i].tangent += T;
				v[i].bitangent += B;
			}
		}

		for (auto &x : v) {
			glm::vec3 t =
				x.tangent -
				x.normal * glm::dot(x.normal, x.tangent); // orthogonalize
			if (glm::length(t) < 1e-6f) // no usable UV triangle
				t = glm::cross(x.normal, std::abs(x.normal.y) < 0.9f
											 ? glm::vec3(0, 1, 0)
											 : glm::vec3(1, 0, 0));
			x.tangent = glm::normalize(t);
			float h =
				glm::dot(glm::cross(x.normal, x.tangent), x.bitangent) < 0.0f
					? -1.0f
					: 1.0f;
			x.bitangent = glm::cross(x.normal, x.tangent) * h;
		}
	}

	inline void whiteTxt(unsigned int& whiteTex) {
		unsigned char white[4] = {255, 255, 255, 255};
		glGenTextures(1, &whiteTex);
		glBindTexture(GL_TEXTURE_2D, whiteTex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA,
					 GL_UNSIGNED_BYTE, white);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
						GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	inline void genTexColored(unsigned int &Tex, int r, int g, int b, int a) {
		unsigned char color[4] = {r, g, b, a};
		glGenTextures(1, &Tex);
		glBindTexture(GL_TEXTURE_2D, Tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA,
					 GL_UNSIGNED_BYTE, color);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	inline std::vector<glm::vec4> getFrustumCornersWSpace(const glm::mat4& projview)
	{
		const glm::mat4 inv = glm::inverse(projview);
		std::vector<glm::vec4> fCorners;

		for (unsigned int x = 0; x < 2; ++x) {
			for (unsigned int y = 0; y < 2; ++y) {
				for (unsigned int z = 0; z < 2; ++z) {
					const glm::vec4 pt =
						inv * glm::vec4(
							2.0f * x - 1.0f, 
							2.0f * y - 1.0f,
							2.0f * z - 1.0f, 
							1.0f
						);
					fCorners.push_back(pt / pt.w);
				}
			}
		}
		return fCorners;
	}

	inline glm::mat4 getDirLightSpaceMatrix(float &nearP, float &farP,
		const glm::mat4& view, float& wh,
		float& fov, glm::vec3& lightDir, int& shadowMapResolution)
	{
		glm::mat4 proj = glm::perspective(glm::radians(fov), wh, nearP, farP);
		const std::vector<glm::vec4> corners =
			h32rf::getFrustumCornersWSpace(proj * view);

		glm::vec3 center = glm::vec3(0.0f);

		for (const glm::vec4 &v : corners)
			center += glm::vec3(v);

		center /= corners.size();

		float radius = 0.0f;

		for (const glm::vec4 &v : corners) {
			float distance = glm ::length(glm ::vec3(v) - center);
			radius = std::max(radius, distance);
		}

		radius = std::ceil(radius * 16.0f) / 16.0f;
		radius = std::max(radius, 0.01f);

		glm::vec3 dir = glm::normalize(lightDir);

		glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

		glm::vec3 up = std::abs(glm::dot(dir, worldUp)) > 0.99f
						   ? glm::vec3(0.0f, 0.0f, 1.0f)
						   : worldUp;

		const glm::mat4 lightView = glm::lookAt(center - dir, center, up);

		float minZ = std::numeric_limits<float>::max();
		float maxZ = std::numeric_limits<float>::lowest();

		for (const auto &v : corners) {
			const auto trf = lightView * v;
			
			minZ = std::min(minZ, trf.z);
			maxZ = std::max(maxZ, trf.z);
		}

		constexpr float zMult = 10.0f;
		if (minZ < 0) {
			minZ *= zMult;
		} else {
			minZ /= zMult;
		}
		if (maxZ < 0) {
			maxZ /= zMult;
		} else {
			maxZ *= zMult;
		}

		glm::mat4 lightProjection =
			glm::ortho(-radius, radius, -radius, radius, minZ, maxZ);

		glm::vec4 shadowOrigin =
			lightProjection * lightView * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

		float halfResolution = static_cast<float>(shadowMapResolution) * 0.5f;

		float originTexelX = shadowOrigin.x * halfResolution;
		float originTexelY = shadowOrigin.y * halfResolution;

		float offsetX = (std::round(originTexelX) - originTexelX) *
						(2.0f / shadowMapResolution);

		float offsetY = (std::round(originTexelY) - originTexelY) *
						(2.0f / shadowMapResolution);

		lightProjection[3][0] += offsetX;
		lightProjection[3][1] += offsetY;

		return lightProjection * lightView;
	}

	inline std::vector<float> calculateCascadeBlendHalfWidths(
		float nearP, float farP, const std::vector<float> &shadowCascadeLevels,
		float blendFraction) {
		std::vector<float> halfWidths;

		halfWidths.reserve(shadowCascadeLevels.size());

		blendFraction = std::max(0.0f, std::min(blendFraction, 0.49f));

		for (size_t i = 0; i < shadowCascadeLevels.size(); ++i) {

			float previousSplit = (i == 0) ? nearP : shadowCascadeLevels[i - 1];

			float nextSplit = (i + 1 < shadowCascadeLevels.size())
								  ? shadowCascadeLevels[i + 1]
								  : farP;

			float leftInterval = shadowCascadeLevels[i] - previousSplit;

			float rightInterval = nextSplit - shadowCascadeLevels[i];

			float halfWidth =
				std::min(leftInterval, rightInterval) * blendFraction;

			halfWidths.push_back(std::max(0.0f, halfWidth));
		}

		return halfWidths;
	}

	inline std::vector<glm::mat4>getDirLightSpaceMatrices(
						  float &nearP, float &farP, std::vector<float> &shadowCascadeLevels,
						  const glm::mat4 &view, float &wh, float &fov,
						  glm::vec3 &lightDir, int& shadowMapResolution, float blendFraction) 
	{
		std::vector<glm::mat4> ret;

		const std::vector<float> blendHalfWidths =
			calculateCascadeBlendHalfWidths(nearP, farP, shadowCascadeLevels, blendFraction);

		const size_t cascadeCount = shadowCascadeLevels.size() + 1;

		ret.reserve(cascadeCount);

		for (size_t i = 0; i < cascadeCount; ++i) {
			float cascadeNear =
				(i == 0) ? nearP : shadowCascadeLevels[i - 1] - blendHalfWidths[i - 1];
			float cascadeFar =
				(i == shadowCascadeLevels.size()) ? farP : shadowCascadeLevels[i] + blendHalfWidths[i];

			ret.push_back(getDirLightSpaceMatrix(cascadeNear, cascadeFar, view,
												 wh, fov, lightDir,
												 shadowMapResolution));
		}

		return ret;
	}

	inline std::vector<float> calculateCascadeSplits(float nearPlane, float farPlane,
											  int cascadeCount, float lambda) {
		std::vector<float> splits;

		for (int i = 1; i < cascadeCount; ++i) {
			float p = static_cast<float>(i) / cascadeCount;

			// Uniform split
			float uniform = nearPlane + (farPlane - nearPlane) * p;

			// Logarithmic split
			float logarithmic = nearPlane * std::pow(farPlane / nearPlane, p);

			// Blend both approaches
			float split = lambda * logarithmic + (1.0f - lambda) * uniform;

			splits.push_back(split);
		}

		return splits;
	}
	
}
#endif