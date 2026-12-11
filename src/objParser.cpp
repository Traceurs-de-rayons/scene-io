#include "objParser.hpp"

#include <memory>
#include <unordered_map>

namespace sceneIO::obj {

namespace {

using ::tdr::obj::Index;

struct IndexHash {
	size_t operator()(const Index& k) const noexcept {
		size_t seed = static_cast<uint32_t>(k.vertexIndex) + 0x9e3779b9;
		seed ^= static_cast<uint32_t>(k.texcoordIndex) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
		seed ^= static_cast<uint32_t>(k.normalIndex) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
		return seed;
	}
};

vec3 readVec3(const std::vector<float>& data, int index) {
	const float* p = &data[3 * static_cast<size_t>(index)];
	return vec3(p[0], p[1], p[2]);
}

vec2 readVec2(const std::vector<float>& data, int index) {
	const float* p = &data[2 * static_cast<size_t>(index)];
	return vec2(p[0], p[1]);
}

vec3 faceNormal(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& face) {
	const vec3& origin = vertices[face[0]].pos;
	vec3 n(0);

	for (size_t i = 1; i + 1 < face.size(); i++)
		n = n + vec3::cross(vertices[face[i]].pos - origin, vertices[face[i + 1]].pos - origin);
	return n;
}

}

void toAsset(const ::tdr::obj::ObjReader& reader, Asset& asset) {
	const ::tdr::obj::Attrib& attrib = reader.getAttrib();
	const std::vector<::tdr::obj::Material>& materials = reader.getMaterials();

	Asset::ObjectData objAsset;
	std::vector<uint32_t> face;

	for (const ::tdr::obj::Shape& shape : reader.getShapes())
	{
		auto mesh = std::make_unique<Mesh>(shape.name);
		std::vector<Vertex>& vertices = mesh->vertices_;

		std::unordered_map<Index, uint32_t, IndexHash> vertexMap;

		SubMesh* subMesh = nullptr;
		int subMeshMaterial = -1;
		size_t offset = 0;

		for (size_t f = 0; f < shape.mesh.numFaceVertices.size(); f++)
		{
			uint32_t cornerCount = shape.mesh.numFaceVertices[f];
			int material = shape.mesh.materialIds[f];

			if (!subMesh || material != subMeshMaterial)
			{
				mesh->subMeshes_.push_back(std::make_unique<SubMesh>(material < 0 ? "default" : materials[material].name));
				subMesh = mesh->subMeshes_.back().get();
				subMeshMaterial = material;
			}

			face.clear();
			bool missingNormal = false;

			for (uint32_t c = 0; c < cornerCount; c++)
			{
				const Index& corner = shape.mesh.indices[offset + c];
				auto [it, inserted] = vertexMap.try_emplace(corner, static_cast<uint32_t>(vertices.size()));

				if (inserted)
				{
					Vertex vertex;
					vertex.pos    = readVec3(attrib.vertices, corner.vertexIndex);
					vertex.uv     = corner.texcoordIndex >= 0 ? readVec2(attrib.texcoords, corner.texcoordIndex) : vec2(0);
					vertex.normal = corner.normalIndex >= 0 ? readVec3(attrib.normals, corner.normalIndex) : vec3(0);
					vertices.push_back(vertex);
				}
				if (corner.normalIndex < 0)
					missingNormal = true;

				face.push_back(it->second);
			}
			offset += cornerCount;

			if (missingNormal)
			{
				vec3 normal = faceNormal(vertices, face).normalized();
				for (uint32_t i : face)
				{
					if (vertices[i].normal == vec3(0))
						vertices[i].normal = normal;
				}
			}

			for (size_t i = 1; i + 1 < face.size(); i++)
			{
				subMesh->indices_.push_back(face[0]);
				subMesh->indices_.push_back(face[i]);
				subMesh->indices_.push_back(face[i + 1]);
			}
		}

		objAsset.meshes.push_back(std::move(mesh));
	}

	asset.content_ = std::move(objAsset);
}

std::vector<ObjError> parseObj(Asset& asset, const std::string& path) {
	::tdr::obj::ObjReader reader;
	reader.parseFromFile(path);
	toAsset(reader, asset);
	return reader.getErrors();
}

std::vector<ObjError> parseObj(Asset& asset, std::istream& in, const ::tdr::obj::ReaderConfig& config) {
	::tdr::obj::ObjReader reader;
	reader.parseFromStream(in, config);
	toAsset(reader, asset);
	return reader.getErrors();
}

}
