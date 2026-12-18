#ifndef FLAT_LUA_MANAGER_H
#define FLAT_LUA_MANAGER_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <string>

/// FlatLuaEditor.qml: the games' flat Lua data (the V4 games, Rugby League Live 3 / 4 and Don Bradman Cricket 17) (flatluadata.blob.dat + flatluadata.init.blob.luadata, see
/// flat_lua_data.h) in the Lua editor (LuaEditor.qml, whose manager API this has: openLuaAt / checkLua / saveLua and
/// their signals). Opened by double clicking either file; your edited copies in the mods folder are opened when
/// they're there. Save to Mods compiles the text back and writes the three flatluadata files into the mods folder.
class FlatLuaManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)

public:
    explicit FlatLuaManager(QObject* parent = nullptr);

    /// The flatluadata files' path hashes in the loaded game ("flatluadata" / "flatluadata.init" /
    /// "flatluadata.init.debug" of type "blob", in the game's hash scheme: V4 FNV-1a 64 of "flatluadata.blob", V1 / V2
    /// MurmurHash2 of "flatluadata.blob.pc", V3 FNV-1a 32 after the game key).
    static bool isFlatLuaHash(const QString& hexHash);

    bool busy() const { return m_busy; }
    QString statusText() const { return m_status; }

    /// Reads and decompiles the files on a worker thread: luaOpened() or luaOpenFailed(). (The index is unused: the
    /// editor's request() passes one.)
    Q_INVOKABLE void openLuaAt(int fileIndex = 0);
    /// Compiles without saving: { ok, line, error }.
    Q_INVOKABLE QVariantMap checkLua(int entry, const QString& source) const;
    /// Compiles and writes the files into the mods folder: false + luaCompileFailed() when it doesn't compile, else
    /// changesSaved() (or processComplete(false, why) when a file couldn't be written).
    Q_INVOKABLE bool saveLua(int entry, const QString& source, bool rebuild = true);

signals:
    void busyChanged();
    void statusChanged();
    void luaOpened(int entry, const QString& path, const QString& source, bool writable, const QString& note);
    void luaOpenFailed(const QString& path, const QString& error);
    void luaCompileFailed(int line, const QString& error);
    void changesSaved(const QString& target);
    void processComplete(bool success, const QString& message);

private:
    void setBusy(bool busy, const QString& status = QString());

    bool m_busy = false;
    QString m_status;
    std::string m_scriptRoot;   // The game's debug file script folder (FlatLuaData::scriptRootOf).
};

#endif // FLAT_LUA_MANAGER_H
