#include "flat_lua_manager.h"

#include "app_orchestrator.h"
#include "blobset_asset_reader.h"
#include "blobset_entry_registry.h"
#include "core_defs.h"
#include "flat_lua_data.h"
#include "hash_utility.h"
#include "lua_script.h"

#include <QDir>
#include <QFile>
#include <QPointer>
#include <QRegularExpression>
#include <QThreadPool>
#include <QTimer>

#include <stdexcept>

using namespace Qt::StringLiterals;

namespace {

struct FlatFile {
    const char* asset;  // The engine's name: hashed as "<asset>.blob" (V1 / V2: "<asset>.blob.<platform>").
    const char* path;   // Its usual workspace path.
};
constexpr FlatFile kBlob{"flatluadata", "flatluadata.blob.dat"};
constexpr FlatFile kInit{"flatluadata.init", "flatluadata.init.blob.luadata"};
constexpr FlatFile kDebug{"flatluadata.init.debug", "flatluadata.init.debug.blob.luadata"};

// The file's hash in the loaded game (V4 games when none is loaded): RL26 80252E7E5E35E6C5, RLL3 / RLL4 / DBC17
// F5F078C2, ...
QString hashOf(const AppOrchestrator* orchestrator, const FlatFile& file) {
    const int version = orchestrator ? orchestrator->blobsetVersion() : int(CoreDefs::BlobsetVersion::V4);
    const int platform = orchestrator ? orchestrator->platform() : 0;
    const QString gameKey = orchestrator ? BlobsetHash::gameKeyFor(orchestrator->currentGameName()) : QString();
    const BlobsetHash::AssetKey key{QString::fromLatin1(file.asset), u"blob"_s};
    return BlobsetEntryRegistry::makeKey(BlobsetHash::hashForAsset(version, key, platform, gameKey));
}

QString workspacePath(const AppOrchestrator* orchestrator, const FlatFile& file) {
    QString path = orchestrator ? orchestrator->pathFromHash(hashOf(orchestrator, file)) : QString();
    if (path.isEmpty())
        path = QString::fromLatin1(file.path);
    return path.replace(u'\\', u'/');
}

std::string toStd(const QByteArray& data) {
    return std::string(data.constData(), size_t(data.size()));
}
QByteArray fromStd(const std::string& data) {
    return QByteArray(data.data(), qsizetype(data.size()));
}

// An expression the game evaluates at start up: valid Lua? ("return <expression>" compiled with LuaJIT.)
bool checkExpression(const std::string& expression, std::string& why) {
    const LuaScript::Compiled compiled = LuaScript::compile(u"return "_s + QString::fromUtf8(expression), u"expression"_s,
                                                            LuaScript::kFlagStrip);
    if (compiled.ok)
        return true;
    static const QRegularExpression where(u"^.*?:\\d+:\\s*"_s);
    why = QString(compiled.error).remove(where).toStdString();
    return false;
}

struct Loaded {
    bool ok = false;
    QString source, error, note;
    bool writable = false;
    std::string scriptRoot = FlatLuaData::kDefaultScriptRoot;
};

} // namespace

FlatLuaManager::FlatLuaManager(QObject* parent) : QObject(parent) {}

bool FlatLuaManager::isFlatLuaHash(const QString& hexHash) {
    const QString key = BlobsetEntryRegistry::normalizeKey(hexHash);
    if (key.isEmpty())
        return false;
    const AppOrchestrator* orchestrator = AppOrchestrator::instance();
    for (const FlatFile& f : {kBlob, kInit, kDebug})
        if (key == hashOf(orchestrator, f))
            return true;
    return false;
}

void FlatLuaManager::setBusy(bool busy, const QString& status) {
    if (m_status != status) {
        m_status = status;
        emit statusChanged();
    }
    if (m_busy != busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void FlatLuaManager::openLuaAt(int) {
    if (m_busy)
        return;
    AppOrchestrator* orchestrator = AppOrchestrator::instance();
    const QString blobPath = workspacePath(orchestrator, kBlob);
    if (!orchestrator) {
        emit luaOpenFailed(blobPath, u"The application orchestrator is unavailable."_s);
        return;
    }

    // What the worker needs, read here (the orchestrator lives on this thread).
    struct Source {
        QString blobPath, initPath, blobMod, initMod, debugMod;
        BlobsetEntry blob, init, debug;
        bool hasBlob = false, hasInit = false, hasDebug = false;
        QString location;
        int version = 0, platform = 0;
        bool writable = false;
    } in;
    in.blobPath = blobPath;
    in.initPath = workspacePath(orchestrator, kInit);
    // Your saved copies, when both are in the mods folder (they go together).
    if (orchestrator->hasModFile(in.blobPath) && orchestrator->hasModFile(in.initPath)) {
        in.blobMod = orchestrator->modFilePath(in.blobPath);
        in.initMod = orchestrator->modFilePath(in.initPath);
        const QString debugPath = workspacePath(orchestrator, kDebug);
        if (orchestrator->hasModFile(debugPath))
            in.debugMod = orchestrator->modFilePath(debugPath);
    }
    in.hasBlob = BlobsetEntryRegistry::findEntry(hashOf(orchestrator, kBlob), in.blob);
    in.hasInit = BlobsetEntryRegistry::findEntry(hashOf(orchestrator, kInit), in.init);
    in.hasDebug = BlobsetEntryRegistry::findEntry(hashOf(orchestrator, kDebug), in.debug);
    in.location = orchestrator->assetLocation();
    in.version = orchestrator->blobsetVersion();
    in.platform = orchestrator->platform();
    in.writable = !orchestrator->modsFolderPath().isEmpty();

    setBusy(true, u"Decompiling the flat Lua data..."_s);
    QPointer<FlatLuaManager> self(this);
    QThreadPool::globalInstance()->start([self, in]() {
        Loaded out;
        try {
            QByteArray blob, init;
            if (!in.blobMod.isEmpty()) {
                QFile b(in.blobMod), i(in.initMod);
                if (!b.open(QIODevice::ReadOnly) || !i.open(QIODevice::ReadOnly))
                    throw std::runtime_error("Could not read your copies in the mods folder.");
                blob = b.readAll();
                init = i.readAll();
                out.note = u"Your edited copy from the mods folder."_s;
            } else {
                if (!in.hasBlob || !in.hasInit)
                    throw std::runtime_error("flatluadata.blob.dat and flatluadata.init.blob.luadata aren't both in the "
                                             "loaded blobset.");
                blob = BlobsetAssetReader::read(in.blob, in.location, in.version, in.platform);
                init = BlobsetAssetReader::read(in.init, in.location, in.version, in.platform);
            }
            std::string source, error;
            if (!FlatLuaData::decompile(toStd(blob), toStd(init), source, error))
                throw std::runtime_error(error);
            out.source = QString::fromUtf8(source.data(), qsizetype(source.size()));
            out.ok = true;
            out.writable = in.writable;
            if (!in.writable)
                out.note = u"Read only: load the game to save into its mods folder."_s;
            // The script folder the game's debug file names ("rll4/" in RLL4, "src/script-game/" in the V4 games),
            // so a rebuilt one names the same scripts. Optional: the V4 one when it can't be read.
            try {
                QByteArray debug;
                if (!in.debugMod.isEmpty()) {
                    QFile d(in.debugMod);
                    if (d.open(QIODevice::ReadOnly))
                        debug = d.readAll();
                } else if (in.hasDebug) {
                    debug = BlobsetAssetReader::read(in.debug, in.location, in.version, in.platform);
                }
                out.scriptRoot = FlatLuaData::scriptRootOf(toStd(debug));
            } catch (const std::exception&) {
            }
        } catch (const std::exception& ex) {
            out.error = QString::fromUtf8(ex.what());
        }
        QMetaObject::invokeMethod(self.data(), [self, out, path = in.blobPath]() {
            if (!self)
                return;
            self->setBusy(false);
            if (out.ok) {
                self->m_scriptRoot = out.scriptRoot;
                emit self->luaOpened(0, path, out.source, out.writable, out.note);
            }
            else
                emit self->luaOpenFailed(path, out.error);
        }, Qt::QueuedConnection);
    });
}

QVariantMap FlatLuaManager::checkLua(int, const QString& source) const {
    FlatLuaData::Compiled compiled;
    std::string error;
    int line = 0;
    const bool ok = FlatLuaData::compile(source.toStdString(), compiled, error, line, checkExpression);
    return {{u"ok"_s, ok}, {u"line"_s, line}, {u"error"_s, QString::fromStdString(error)}};
}

bool FlatLuaManager::saveLua(int, const QString& source, bool) {
    AppOrchestrator* orchestrator = AppOrchestrator::instance();
    if (!orchestrator || orchestrator->modsFolderPath().isEmpty()) {
        emit luaCompileFailed(0, u"Load the game first: the files are saved into its mods folder."_s);
        return false;
    }
    FlatLuaData::Compiled compiled;
    std::string error;
    int line = 0;
    if (!FlatLuaData::compile(source.toStdString(), compiled, error, line, checkExpression,
                              m_scriptRoot.empty() ? std::string(FlatLuaData::kDefaultScriptRoot) : m_scriptRoot)) {
        emit luaCompileFailed(line, QString::fromStdString(error));
        return false;
    }

    // The three files go together: the init file points into the blob, the debug file follows the init file.
    QStringList written;
    QString failure;
    for (const auto& [file, data] : {std::pair{kBlob, &compiled.blob}, std::pair{kInit, &compiled.init},
                                     std::pair{kDebug, &compiled.debug}}) {
        const QVariantMap result = orchestrator->writeModFile(workspacePath(orchestrator, file), fromStd(*data));
        if (!result.value(u"ok"_s).toBool()) {
            failure = result.value(u"message"_s).toString();
            break;
        }
        written << QDir::toNativeSeparators(result.value(u"target"_s).toString());
    }
    // After saveLua() returns (the editor waits for these).
    QTimer::singleShot(0, this, [this, written, failure]() {
        if (failure.isEmpty())
            emit changesSaved(written.join(u", "_s));
        else
            emit processComplete(false, failure);
    });
    return true;
}
