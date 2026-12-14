#include "flat_lua_manager.h"

#include "app_orchestrator.h"
#include "blobset_asset_reader.h"
#include "blobset_entry_registry.h"
#include "core_defs.h"
#include "flat_lua_data.h"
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
    const char* hash;   // V4 path hash (FNV-1a 64 of "<name>.<type>").
    const char* path;   // Its usual workspace path.
};
constexpr FlatFile kBlob{"80252e7e5e35e6c5", "flatluadata.blob.dat"};
constexpr FlatFile kInit{"4a21205ec9447a45", "flatluadata.init.blob.luadata"};
constexpr FlatFile kDebug{"820c361a68b2e98a", "flatluadata.init.debug.blob.luadata"};

QString workspacePath(const AppOrchestrator* orchestrator, const FlatFile& file) {
    QString path = orchestrator ? orchestrator->pathFromHash(QString::fromLatin1(file.hash)) : QString();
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
};

} // namespace

FlatLuaManager::FlatLuaManager(QObject* parent) : QObject(parent) {}

bool FlatLuaManager::isFlatLuaHash(const QString& hexHash) {
    const QString key = BlobsetEntryRegistry::normalizeKey(hexHash);
    for (const FlatFile& f : {kBlob, kInit, kDebug})
        if (key == BlobsetEntryRegistry::normalizeKey(QString::fromLatin1(f.hash)))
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
        QString blobPath, initPath, blobMod, initMod;
        BlobsetEntry blob, init;
        bool hasBlob = false, hasInit = false;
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
    }
    in.hasBlob = BlobsetEntryRegistry::findEntry(QString::fromLatin1(kBlob.hash), in.blob);
    in.hasInit = BlobsetEntryRegistry::findEntry(QString::fromLatin1(kInit.hash), in.init);
    in.location = orchestrator->assetLocation();
    in.version = orchestrator->blobsetVersion();
    in.platform = orchestrator->platform();
    in.writable = in.version == int(CoreDefs::BlobsetVersion::V4) && !orchestrator->modsFolderPath().isEmpty();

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
                out.note = u"Read only: saving needs a V4 game (its mods folder)."_s;
        } catch (const std::exception& ex) {
            out.error = QString::fromUtf8(ex.what());
        }
        QMetaObject::invokeMethod(self.data(), [self, out, path = in.blobPath]() {
            if (!self)
                return;
            self->setBusy(false);
            if (out.ok)
                emit self->luaOpened(0, path, out.source, out.writable, out.note);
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
    if (!FlatLuaData::compile(source.toStdString(), compiled, error, line, checkExpression)) {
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
