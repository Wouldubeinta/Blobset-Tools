#ifndef MESH_TEXTURE_EXPORT_H
#define MESH_TEXTURE_EXPORT_H

/*
 * Blobset Tools. Written by Wouldubeinta
 * Copyright (C) 2026 Wouldy Mods.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 */

#include "gltf_writer.h"
#include "mesh_file.h"

#include <QHash>
#include <QImage>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

// The Mesh Viewer's textures: what it draws (resolveLook) and its OBJ export, which writes <name>.obj, <name>.mtl
// and the textures the mesh's surfaces use as PNGs in <name>_textures\, so the model opens textured (Blender, ...).
//
// Where the materials are:
//   - Rugby League Live 3 / 4 (and the other 01 BA DC FE games): "<model>.material.mat" next to the mesh.
//   - Rugby League 26 and the other V4 games: a material block inside the mesh.
// Each submesh names its surface; the surface's material lists its textures by path ("col_map" ->
// "props/goalposts/postpads_col"). A texture is found as its own blobset file ("<path>.texture", the V4 games'
// loose .pc.dds files), in the model's "<model>.texpack" TXPK, or in any other TXPK of the game (the older games
// keep most textures in shared packs; the index of every TXPK's textures is built once per loaded blobset).
//
// The UVs are the mesh's own; OBJ's V runs bottom up, so MeshFile::toObj() writes 1 - v and the PNGs keep the
// textures' own top-down row order.
class MeshTextureExport {
public:
    // What the export needs from the loaded game (read on the GUI thread, the export then runs on a worker).
    struct Context {
        QString assetLocation;
        int version = 0;
        int platform = 0;
        QString gameKey;
        QStringList txpkKeys;   // Blobset keys of every mapped .txpk.
        bool valid = false;
    };
    static Context currentContext();

    struct Result {
        bool ok = false;
        QString message;
    };

    // Progress (0 - 1, what it's doing): called from worker threads. Cancelled: polled, true = stop.
    using Progress = std::function<void(double fraction, const QString& stage)>;
    using Cancelled = std::function<bool()>;

    // What the Mesh Viewer draws: each submesh's material (-1 = none) and each material's colour texture as a PNG
    // in `pngDir` ("" when it has none or it wasn't found), scaled down to `maxSize`. Textures are read once and
    // decoded on every core; their PNGs are reused for the rest of the session (meshes share textures).
    struct Look {
        QList<int> submeshMaterial;
        QStringList files;
        QList<bool> transparent;   // The colour texture has see-through pixels (drawn alpha tested).
        // Per material: its decal texture as a PNG ("" = none). PSSG uniforms / bodies: logos and numbers the game
        // draws over the colour texture with the mesh's second UV set (MeshFile::displayUv2).
        QStringList decalFiles;
        QStringList missing;
        int found = 0;
    };
    static Look resolveLook(const MeshFile& mesh, const QString& meshPath, const Context& context,
                            const QString& pngDir, int maxSize,
                            const Progress& progress = nullptr, const Cancelled& cancelled = nullptr);

    // Loose textures by path ("characters/hair/textures/short_col"): only those that are in the blobset are read,
    // decoded (scaled down to `maxSize`, 0 = as stored). Keys are the lower case paths. Any thread.
    static bool hasTexture(const Context& context, const QString& path);
    static QHash<QString, QImage> fetchImages(const QStringList& paths, const Context& context, int maxSize = 0);
    /// fetchImages, and textures in texture packs too (the older games keep most of theirs in them): the first call
    /// indexes every TXPK of the blobset.
    static QHash<QString, QImage> fetchPackImages(const QStringList& paths, const Context& context, int maxSize = 0);
    // Any asset's data (main + vram), empty when it isn't in the blobset.
    static QByteArray readAssetData(const Context& context, const QString& path, const QString& type);

    // `meshPath`: the mesh's workspace path ("props/balls/models/ball.model.mesh"); it names the material file
    // of the older games and the model's texpack. Writes into `outDir`.
    static Result exportObj(const MeshFile& mesh, const QString& meshPath, const QString& outDir,
                            const QString& baseName, const Context& context, const Progress& progress = nullptr);

    // glTF 2.0 binary, <name>.glb (one file, the textures inside; Blender: File > Import > glTF 2.0): the mesh with
    // its materials as glTF PBR (colour, normal map, RL26's "mat" maps as metallic / roughness / occlusion, the
    // stadiums' baked light maps as occlusion on the second UV set; every texture a material names is listed in its
    // extras), vertex colours, both UV sets, the blend shapes as shape keys (at `morphWeights`), and the armature:
    // a PSSG scene's own skeleton, or the game's rig for its skinned character parts (RigFile).
    static Result exportGltf(const MeshFile& mesh, const QString& meshPath, const QString& outDir,
                             const QString& baseName, const Context& context,
                             const QHash<QString, float>& morphWeights = {}, const Progress& progress = nullptr);

    // ---- glTF helpers (also used by the 3D Player Appearance Editors' export) ----
    static QByteArray pngBytes(const QImage& image);
    /// RL26's "mat" maps (R metalness, G gloss, B occlusion) in glTF's layout: R occlusion, G roughness, B metalness.
    static QImage gltfMetalRough(const QImage& mat);
    /// A normal map with X / Y / Z in R / G / B: a swizzled one (X in alpha, Y in green: RLL4's kits) is rebuilt.
    static QImage gltfNormal(const QImage& normal);
    /// The mesh's vertex data as a glTF mesh (no primitives yet): positions, normals, UVs, colours, skinning, and
    /// its blend shapes as morph targets at `morphWeights`. `base`: the vertices without any morph applied.
    static Gltf::Mesh gltfMesh(const MeshFile& mesh, const QString& name, const QHash<QString, float>& morphWeights,
                               const QByteArray& base = QByteArray());
    /// The game's character rig (rigs/player_male, RLL4 rigs/cricket_male) as a skin, when one has more joints than
    /// the highest joint index the skinned parts use (`highestJoint`). False when none fits.
    static bool loadRig(const Context& context, int highestJoint, Gltf::Skin* skin);
};

#endif // MESH_TEXTURE_EXPORT_H
