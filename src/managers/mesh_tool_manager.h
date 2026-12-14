#ifndef MESH_TOOL_MANAGER_H
#define MESH_TOOL_MANAGER_H

#include "mesh_file.h"

#include <QFuture>
#include <QList>
#include <QMap>
#include <QObject>
#include <QTemporaryDir>
#include <QVariantList>
#include <QQmlEngine>
#include <QString>
#include <QVector3D>
#include <QtQuick3D/QQuick3DGeometry>

#include <atomic>
#include <memory>

/// The decoded mesh as Qt Quick 3D geometry: one triangle list, float position / normal / uv per vertex.
class MeshGeometry : public QQuick3DGeometry {
    Q_OBJECT
    QML_ANONYMOUS

public:
    explicit MeshGeometry(QQuick3DObject* parent = nullptr);

    void setMesh(const MeshFile& mesh);
    // Some submeshes of the mesh only (the ones drawn with one material).
    void setPart(const MeshFile& mesh, const QByteArray& vertices, const QList<int>& submeshes);
    void clearMesh();

    // The mesh's display vertices with V flipped: the meshes' UVs are top-left based (Direct3D), Qt Quick 3D's
    // bottom-left based (OpenGL).
    static QByteArray quick3DVertices(const MeshFile& mesh);
    // The decal layer's vertices: the mesh's second UV set (V flipped the same way) in place of the first, the
    // positions pushed a hair out along the normals so the layer draws over the surface (empty when there is none).
    static QByteArray decalVertices(const MeshFile& mesh);
};

/// MeshViewer.qml: loads a .mesh out of the loaded blobset, shows it in 3D and extracts it (original or OBJ).
class MeshToolManager : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(MeshGeometry* geometry READ geometry CONSTANT)
    Q_PROPERTY(bool loaded READ loaded NOTIFY meshChanged)
    Q_PROPERTY(QString sourceName READ sourceName NOTIFY meshChanged)
    Q_PROPERTY(QString formatName READ formatName NOTIFY meshChanged)
    Q_PROPERTY(int vertexCount READ vertexCount NOTIFY meshChanged)
    Q_PROPERTY(int triangleCount READ triangleCount NOTIFY meshChanged)
    Q_PROPERTY(int submeshCount READ submeshCount NOTIFY meshChanged)
    Q_PROPERTY(QVector3D center READ center NOTIFY meshChanged)
    Q_PROPERTY(QVector3D size READ size NOTIFY meshChanged)
    Q_PROPERTY(float radius READ radius NOTIFY meshChanged)    // Bounding sphere, for the camera distance.
    Q_PROPERTY(QString infoLine READ infoLine NOTIFY meshChanged)

    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(bool statusOk READ statusOk NOTIFY statusChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)          // An OBJ export (with textures) is running.
    // What is drawn: { geometry, texture (file URL, "" = none), transparent }. The whole mesh untextured until the
    // textures are in, then one part per material.
    Q_PROPERTY(QVariantList parts READ parts NOTIFY partsChanged)
    Q_PROPERTY(QString textureInfo READ textureInfo NOTIFY partsChanged)   // "12 textures", "Loading textures..."
    // The textures loading in the background: progress 0 - 1 and what it's doing.
    Q_PROPERTY(bool texturesLoading READ texturesLoading NOTIFY textureProgressChanged)
    Q_PROPERTY(double textureProgress READ textureProgress NOTIFY textureProgressChanged)
    Q_PROPERTY(QString textureStage READ textureStage NOTIFY textureProgressChanged)
    // A morph pack's blend shapes (Rugby League Live 2's heads and hair): { name, label, weight 0 - 1 }, empty for
    // other meshes.
    Q_PROPERTY(QVariantList morphs READ morphs NOTIFY morphsChanged)

public:
    explicit MeshToolManager(QObject* parent = nullptr);
    ~MeshToolManager() override;

    MeshGeometry* geometry() const { return m_geometry; }
    bool loaded() const { return m_loaded; }
    QString sourceName() const { return m_sourceName; }
    QString formatName() const { return m_mesh.formatName; }
    int vertexCount() const { return int(m_mesh.vertexCount); }
    int triangleCount() const { return int(m_mesh.triangleCount()); }
    int submeshCount() const { return int(m_mesh.submeshes.size()); }
    QVector3D center() const { return (m_mesh.boundsMin + m_mesh.boundsMax) / 2; }
    QVector3D size() const { return m_mesh.boundsMax - m_mesh.boundsMin; }
    float radius() const;
    QString infoLine() const;

    QString statusText() const { return m_statusText; }
    bool statusOk() const { return m_statusOk; }
    QString appVersion() const;
    bool busy() const { return m_busy; }
    QVariantList parts() const { return m_parts; }
    QString textureInfo() const { return m_textureInfo; }
    bool texturesLoading() const { return m_texturesLoading; }
    double textureProgress() const { return m_textureProgress; }
    QString textureStage() const { return m_textureStage; }
    QVariantList morphs() const;

    /// Loads the mesh registered under that path hash. displayName (the workspace path) names extracted files.
    Q_INVOKABLE void loadMeshFromBlobset(const QString& hexHash, const QString& displayName = QString());

    /// format: "mesh" (the original main section) or "obj" (Wavefront OBJ of what is shown, with an .mtl and the
    /// textures its surfaces use as PNGs in <name>_textures - see MeshTextureExport). The OBJ export runs in the
    /// background (busy); the status says what was written.
    Q_INVOKABLE void extract(const QString& outDirPath, const QString& format);

    /// A morph pack's blend shape weight (0 - 1); the shown mesh (and an OBJ extracted after) follows it.
    Q_INVOKABLE void setMorphWeight(const QString& name, double weight);
    /// Back to the pack's own look: the player's face and hair morphs at 1, the creator's sliders at 0.
    Q_INVOKABLE void resetMorphs();

signals:
    void meshChanged();
    void statusChanged();
    void busyChanged();
    void partsChanged();
    void textureProgressChanged();
    void morphsChanged();

private:
    void setStatus(bool ok, const QString& message);
    // Rugby League Live 2's morph packs: the base head / hair they morph, with the pack's blend shapes.
    // `note`: what was left out (a base model that isn't there).
    bool loadMorphPack(QString* error, QString* note);
    // Puts the morph weights into the shown vertices (the parts' geometries are updated in place).
    void applyMorphs();

    MeshGeometry* m_geometry = nullptr;
    MeshFile m_mesh;
    QByteArray m_raw;          // Main section as stored (for "extract original").
    bool m_loaded = false;
    QString m_sourceName;
    QString m_statusText;
    bool m_statusOk = true;
    bool m_busy = false;
    QFuture<void> m_export;

    // Textures: found in the background after a mesh loads (m_loadId tells a stale result apart).
    void loadTextures();
    void clearParts();
    // groups: material index (-1 = none) -> submeshes ({-1, {}}: the whole mesh, untextured); files: each
    // material's texture PNG.
    // decals: each material's decal texture PNG (drawn as an extra, alpha tested part over its submeshes).
    void setParts(const QMap<int, QList<int>>& groups, const QStringList& files, const QList<bool>& transparent,
                  const MeshFile& mesh, const QStringList& decals = {});
    void setTextureProgress(bool loading, double progress, const QString& stage);
    std::shared_ptr<std::atomic<int>> m_currentLoad = std::make_shared<std::atomic<int>>(0);   // Read by the job.
    bool m_texturesLoading = false;
    double m_textureProgress = 0;
    QString m_textureStage;
    int m_loadId = 0;
    QFuture<void> m_textureJob;
    QVariantList m_parts;
    QList<MeshGeometry*> m_partGeometries;
    struct PartInfo {
        QList<int> submeshes;
        bool decal = false;
    };
    QList<PartInfo> m_partInfo;   // Per m_partGeometries entry: what it draws (for applyMorphs()).

    // Morph packs: the unmorphed display vertices, the blend shapes in the pack's order, their weights and the
    // pack's own weights (resetMorphs()).
    QByteArray m_morphBase;
    QStringList m_morphNames;
    QHash<QString, float> m_morphWeights;
    QHash<QString, float> m_morphDefaults;
    QString m_textureInfo;
    QTemporaryDir* m_textureDir = nullptr;   // The decoded textures as PNGs (Texture.source takes files).
};

#endif // MESH_TOOL_MANAGER_H
