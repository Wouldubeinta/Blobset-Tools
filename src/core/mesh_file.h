#ifndef MESH_FILE_H
#define MESH_FILE_H

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector3D>

/// BigAnt static mesh, decoded far enough to display and export it. Two layouts:
///
///  - 02 BA DC FE  (V4, Rugby League 26): everything in the main section, described below.
///  - 01 BA DC FE  (V1 / V2: Rugby League Live 3 PC + PS3, Rugby League Live 4): the main section only holds the
///    description, the vertex and index buffers are in the vram section. See parseLists() in mesh_file.cpp.
///
/// Both layouts describe the mesh with the same lists (vertex formats / shaders, vertex buffers, index buffers,
/// submesh records); V4 meshes may have several vertex buffers, other vertex formats and LODs, which parseLists()
/// handles (only the most detailed LOD is shown).
///
/// The header is a serialized structure whose pointers are self relative (target = pointer position + value):
///
///   0x00  u32 magic 0xFEDCBA02
///   0x04  u32 section count, then one u32 offset per section (absolute)
///   0x30  pointer -> vertex data          (vertex streams, then the index buffer right behind them)
///   0x34  pointer -> end of the index data
///   section 1   +8 pointer -> vertex format name ("PosNrmTan_1UV", ...)
///               +20 u32 stream count, then per stream { offset, size, stride, 1, 4 }
///   section 4   +8 u32 vertex data bytes, +12 u32 index size (2 / 4), +16 u32 index count
///   submeshes   { vertexStart, vertexCount, 0xFFFFFFFF, indexStart, indexCount } records, one after the other;
///               the indices of a submesh are relative to its vertexStart
///
/// "PosNrmTan_*" stream 0 (32 bytes): float3 position, float3 normal, packed tangent.
/// Stream 1: half2 UVs (one pair per UV set). Other vertex formats only have a known float3 position.
/// Found by decoding Rugby League 26 (PC): 95 % of its static meshes check out against every invariant.
class MeshFile {
public:
    struct Stream {
        quint32 offset = 0;
        quint32 size = 0;
        quint32 stride = 0;
    };

    struct Submesh {
        quint32 vertexStart = 0;
        quint32 vertexCount = 0;
        quint32 indexStart = 0;
        quint32 indexCount = 0;
        int surface = -1;   // Index into `surfaces` (the material it's drawn with), -1 = unknown.
    };

    /// One surface (material) of a material block: its name (the mesh's surface name), shader and texture maps
    /// ("col_map" -> "props/goalposts/postpads_col", "nrm_map", "mat_map", ...; the paths have no extension).
    struct Material {
        QString name;
        QString shader;
        QList<QPair<QString, QString>> maps;
        bool punchthrough = false;   // Alpha tested: the colour texture's alpha cuts holes (fences, ...).
        QString map(const QString& slot) const;
    };

    /// A material block (magic 0x23456789): the older games' "<model>.material.mat", embedded in the V4 meshes.
    /// Little or big endian (consoles). Empty when it isn't one.
    static QList<Material> parseMaterials(const QByteArray& data);

    /// Parses a .mesh. `data` is the main section, followed by the vram section when `mainSize` >= 0 (the older
    /// layout keeps its buffers there). Returns false (and the reason in `error`) when it can't be decoded.
    bool parse(const QByteArray& data, QString* error = nullptr, qint64 mainSize = -1);

    /// RL26 skinned model ("<part>.modelcomponent.mdl", magic 0x12345678). Its vertex positions and normals are in
    /// the part's "<part>.blendshapes.mdat"; the model holds the indices, UVs and bone indices. See parseSkinned()
    /// in mesh_file.cpp.
    static bool isSkinnedModel(const QByteArray& data);
    bool parseSkinned(const QByteArray& model, const QByteArray& blendshapes, QString* error = nullptr);
    /// The older games' skinned parts (Rugby League Live 3 / 4: version 16, same magic): the model holds the mesh
    /// records and materials, the base vertices are in the ".blendshapes.mdat" and the indices (main section) and
    /// UVs (vram section) in the part's "<part>.vbo.idx". `vbo` is its main section followed by its vram section,
    /// `vboMainSize` the main section's size. See parseSkinnedV16() in mesh_file.cpp.
    static bool isLegacySkinnedModel(const QByteArray& data);
    bool parseSkinned(const QByteArray& model, const QByteArray& blendshapes, const QByteArray& vbo,
                      qint64 vboMainSize, QString* error = nullptr);
    bool skinned = false;

    /// PSSG scene files (Rugby League Live 2, AFL Live: stadiums, props, heads; magic "PSSG", big endian): every
    /// render node's mesh, placed by the node transforms, one submesh per render instance. Sun flare / glow sprites
    /// are left out. The surfaces are the shader instances, with their materials (colour texture) in pssgMaterials.
    /// See pssg_mesh.cpp.
    static bool isPssg(const QByteArray& data);

    /// Rugby League Live 2's head and hair morph packs ("heads\\<name>.morphpack", mapped as .meshpack): blend shapes
    /// for the PSSG head ("heads\\head_base_mesh.model.m3mp") and hair ("heads\\<name>hair_base_mesh.model.m3mp").
    /// Big endian: u32 count, count x {u32 name hash, u32 offset, u32 size}, then one block per morph target:
    ///   "FA DE", u16 version (3), u16 ?, u16 mesh record size (42), u16 mesh count
    ///   mesh records {char name[32] (the PSSG node: "headMesh_LOD0"), u16 vertex count, u16 first position record,
    ///                 u16 position records, u16 first rotation record, u16 rotation records}
    ///   then sections {u16 type, u16 record size, u16 count, records}: 0x20 position offsets {u16 vertex,
    ///   f32 x, y, z} (at weight 1, in the node's space), 0x30 normal rotations {u16 vertex, f32 quaternion x, y, z, w}.
    /// The name hash is MurmurHash2 (seed 0xDEADBEEF, 4 byte blocks big endian on PS3 / Xbox 360) of
    /// "<morph>.morph": "head_aglenn" (a player's face), "head_jawwidth" (a creator slider, tier2.morphpack),
    /// "aglennhair_aglenn" (his hair fitted to his face), "long_01hair_jawwidth" (a hair style following a slider).
    struct MorphTarget {
        struct Mesh {
            QString name;               // The PSSG node it morphs.
            quint32 vertexCount = 0;    // That node's vertex count (checked before the offsets are used).
            QList<quint32> vertices;
            QList<QVector3D> deltas;
        };
        quint32 hash = 0;
        QString name;                   // The morph's name when known (see above), else "0x<hash>".
        QList<Mesh> meshes;
    };
    static bool isMorphPack(const QByteArray& data);
    static QList<MorphTarget> parseMorphPack(const QByteArray& data, QString* error = nullptr);

    /// `morphTargets`: blend shapes for the scene's nodes (by node id and vertex count), kept in `morphs` by the
    /// target's name, in display space. Stencil shadow volumes and the lower details of "<name>_LOD<n>" nodes are
    /// left out when "<name>_LOD0" is there.
    bool parsePssg(const QByteArray& data, QString* error = nullptr, const QList<MorphTarget>* morphTargets = nullptr);
    /// Adds another PSSG scene's display data (its submeshes, surfaces, materials and morphs) to this one.
    void appendMesh(const MeshFile& other);
    QList<Material> pssgMaterials;
    /// Skinned "_vertCol" meshes: RGBA8 per display vertex (hair: R occlusion, G grey mask, A tip mask), white for
    /// the drawn records without; empty when none has them.
    QByteArray vertexColours;

    /// Skinned models: the blend shapes (face sliders, body shapes) of the drawn vertices, by name: display vertex
    /// indices and their position offsets at weight 1.
    struct Morph {
        QList<quint32> vertices;
        QList<QVector3D> deltas;
    };
    QHash<QString, Morph> morphs;
    /// displayVertices with the blend shapes added (weight per shape name; positions only).
    QByteArray morphedVertices(const QHash<QString, float>& weights) const;

    /// Skinning (the glTF export's armature): per display vertex `skinInfluences` joint indices and weights (0 - 1),
    /// empty when the mesh isn't skinned or its skinning isn't known.
    ///  - RL26 / Rugby 25 skinned models: 5 u16 joint indices per vertex in the model (after the 48 empty bytes), the
    ///    weights u16 (/ 65535) in the .mdat vertices' padding (+12, +14, +28, +30, +44). RLL4: the same weights, u8
    ///    indices ("SkinIndex" in the vertex declaration). The indices are joints of the game's rig
    ///    ("rigs/player_male.rig", RLL4 "rigs/cricket_male.rig": RigFile), which the exporter loads.
    ///  - PSSG: `joints` is the scene's own skeleton (JOINTNODEs); SkinIndices / SkinWeights index each SKINNODE's
    ///    SKINJOINT palette, mapped to `joints`. Meshes under a joint that aren't skinned follow that joint.
    int skinInfluences = 0;
    QList<quint16> skinJoints;
    QList<float> skinWeights;
    struct Joint {
        QString name;
        int parent = -1;   // Index into `joints` (parents come first), -1 = a root.
        // Bind pose relative to the parent: 16 floats, the games' row vector layout (translation last), which is the
        // same 16 floats as glTF's column major column vector matrices.
        float local[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        bool hasInverseBind = false;
        float inverseBind[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    };
    QList<Joint> joints;

    QString formatName;
    QList<Stream> streams;
    QList<Submesh> submeshes;
    quint32 vertexCount = 0;
    quint32 indexCount = 0;
    quint32 indexSize = 2;
    bool storedNormals = false;   // Normals come from the file (otherwise they are computed from the faces).
    bool hasUv = false;

    // Display / export data: interleaved float position (3), normal (3), uv (2) per vertex, and 32 bit indices with
    // each submesh's vertexStart already added, so the whole mesh draws as one triangle list.
    static constexpr int kDisplayStride = 8 * int(sizeof(float));
    QByteArray displayVertices;
    QByteArray displayIndices;
    /// PSSG: the second UV set (2 floats per display vertex; empty when there is none). The decals (a material's
    /// "decal_map": uniform logos and numbers) are drawn with it over the colour texture.
    QByteArray displayUv2;
    QVector3D boundsMin;
    QVector3D boundsMax;

    quint32 triangleCount() const { return indexCount / 3; }
    bool legacyLayout = false;     // 01 BA DC FE (V1 / V2 era)
    int lodCount = 1;              // Detail levels in the file (only the most detailed one is displayed).
    int vertexBufferCount = 1;

    /// The surface names (header pointer at 0x24), in the order the submeshes' surface indices use. The same
    /// name can be listed more than once. Names match the material block's surface names.
    QStringList surfaces;
    /// V4: the material block the mesh carries (the older games keep it in "<model>.material.mat").
    QByteArray materialBlock;

    /// Wavefront OBJ of the display data (one group per submesh). With `mtlFile`, "mtllib" names it and each
    /// submesh uses the material `submeshMaterials[submesh]` (none when empty).
    QByteArray toObj(const QString& name, const QString& mtlFile = QString(),
                     const QStringList& submeshMaterials = QStringList()) const;

private:
    // main: the mesh description; data: where its buffer offsets point (V1/V2: the vram section, V4: the main
    // section from the vertex data on); listStart: where the format / shader list starts (V1/V2 0x30, V4 0x38).
    bool parseLists(const QByteArray& mainPart, const QByteArray& data, qint64 listStart, bool v4, QString* error);
    bool parseSkinnedV16(const QByteArray& model, const QByteArray& blendshapes, const QByteArray& vbo,
                         qint64 vboMainSize, QString* error);
};

#endif // MESH_FILE_H
