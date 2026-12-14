#ifndef GLTF_WRITER_H
#define GLTF_WRITER_H

/*
 * Blobset Tools. Written by Wouldubeinta
 * Copyright (C) 2026 Wouldy Mods.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 */

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/// glTF 2.0 binary (.glb) writer for the Mesh Viewers' and the 3D Player Appearance Editors' exports: meshes (one
/// primitive per material), PBR materials with their textures (embedded PNGs), two UV sets, vertex colours, blend
/// shapes (morph targets, stored sparse, named in extras.targetNames as Blender reads them), and skins (an armature:
/// the joints as nodes, their inverse bind matrices, up to 8 joint weights per vertex). Plain C++17 (no Qt).
///
/// Space: glTF is right handed, Y up, metres; the games' data is written as it is (the same space the OBJ export
/// uses). Matrices are column major, column vectors (glTF's own).
namespace Gltf {

using Extras = std::vector<std::pair<std::string, std::string>>;   // Written as string values of "extras".

struct Image {
    std::string name;
    std::string mimeType = "image/png";
    std::vector<uint8_t> data;
};

struct TextureRef {
    int image = -1;       // Index into Scene::images, -1 = none.
    int texCoord = 0;     // UV set (0 or 1).
    float scale = 1.0f;   // normalTexture.scale / occlusionTexture.strength.
};

struct Material {
    std::string name;
    float baseColor[4] = {1, 1, 1, 1};
    TextureRef baseColorTexture;
    TextureRef metallicRoughnessTexture;   // G roughness, B metalness.
    TextureRef normalTexture;
    TextureRef occlusionTexture;           // R occlusion.
    TextureRef emissiveTexture;
    float emissive[3] = {0, 0, 0};
    float metallic = 0.0f;
    float roughness = 0.8f;
    enum class Alpha { Opaque, Mask, Blend };
    Alpha alpha = Alpha::Opaque;
    float alphaCutoff = 0.5f;
    bool doubleSided = false;
    Extras extras;
};

/// A blend shape: position offsets of some vertices (3 floats each) at weight 1.
struct MorphTarget {
    std::string name;
    std::vector<uint32_t> vertices;
    std::vector<float> deltas;
    float weight = 0.0f;   // The weight it's shown at (the shape key's value).
};

struct Primitive {
    std::vector<uint32_t> indices;   // Triangles.
    int material = -1;
};

struct Mesh {
    std::string name;
    std::vector<float> positions;   // 3 per vertex.
    std::vector<float> normals;     // 3 per vertex, or empty.
    std::vector<float> uv0, uv1;    // 2 per vertex, or empty. V runs top down (the textures' row order).
    std::vector<uint8_t> colours;   // RGBA8 per vertex (COLOR_0: multiplies the base colour), or empty.
    std::vector<uint8_t> masks;     // RGBA8 per vertex that isn't a colour (the hair's occlusion / tip masks): written
                                    // as the custom attribute "_MASKS" (floats 0 - 1), or empty.
    // Skinning: `influences` (1 - 8) joint indices into the skin's joints and weights per vertex, or empty.
    std::vector<uint16_t> joints;
    std::vector<float> weights;
    int influences = 0;
    int skin = -1;
    std::vector<Primitive> primitives;
    std::vector<MorphTarget> morphs;
    Extras extras;
};

struct Joint {
    std::string name;
    int parent = -1;           // Index into the skin's joints (parents come first), -1 = a root.
    float local[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};   // Bind pose, relative to the parent.
    bool hasInverseBind = false;   // Else the inverse of the joint's bind pose world matrix.
    float inverseBind[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    float poseScale = 1.0f;    // A scale the joint is posed with (the head size), on top of the bind pose.
};

struct Skin {
    std::string name;
    std::vector<Joint> joints;
};

struct Scene {
    std::string name;
    std::string generator = "Blobset Tools";
    std::string copyright;
    std::vector<Image> images;
    std::vector<Material> materials;
    std::vector<Mesh> meshes;
    std::vector<Skin> skins;
    Extras extras;
};

/// The scene as a .glb file. Empty (and `error` set) when it can't be written.
std::vector<uint8_t> toGlb(const Scene& scene, std::string* error = nullptr);

/// Helpers: a row vector matrix (translation in the last row: the games' layout) as glTF's column vector one is the
/// same 16 floats; the inverse of a 4x4 matrix (false when singular).
bool invert(const float m[16], float out[16]);
void multiply(const float a[16], const float b[16], float out[16]);   // out = a * b (column major).

} // namespace Gltf

#endif // GLTF_WRITER_H
