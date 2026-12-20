/*
 * Blobset Tools. Written by Wouldubeinta
 * Copyright (C) 2026 Wouldy Mods.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 */

#include "r25_save_editor_manager.h"

#include "app_orchestrator.h"
#include "app_paths.h"
#include "bigant_database.h"
#include "blobset_entry_registry.h"
#include "career_match_stats.h"
#include "dds_image_provider.h"
#include "m3mp_tool_manager.h"
#include "player_rating.h"
#include "r25_lists.h"
#include "rl26_save.h"
#include "rl26_user_content.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <QtEndian>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <tuple>

using namespace Qt::StringLiterals;

namespace {

constexpr quint32 kMagic = 0x1234EDBCu;

struct NameEntry {
    quint32 hash;
    const char* name;
};
// Rugby League 26's names (the same hashes), then Rugby 25's own (which win where they differ).
constexpr NameEntry kRl26Names[] = {
#include "rl26_career_names.inc"
};
constexpr NameEntry kR25Names[] = {
#include "r25_save_names.inc"
};

const QHash<quint32, QString>& nameTable() {
    static const QHash<quint32, QString> table = [] {
        QHash<quint32, QString> t;
        for (const NameEntry& e : std::as_const(kRl26Names))
            t.insert(e.hash, QString::fromLatin1(e.name));
        for (const NameEntry& e : std::as_const(kR25Names))
            t.insert(e.hash, QString::fromLatin1(e.name));
        return t;
    }();
    return table;
}

int builtinSize(quint16 kind) {
    switch (kind) {
    case 0xFDE8: case 0xFDE9: case 0xFDEA: case 0xFDEB: case 0xFFFF: return 1;
    case 0xFDEC: case 0xFDED: return 2;
    case 0xFDEE: case 0xFDEF: case 0xFDF2: return 4;
    case 0xFDF0: case 0xFDF1: case 0xFDF3: return 8;
    default: return 0;
    }
}
bool builtinSigned(quint16 kind) {
    return kind == 0xFDE9 || kind == 0xFDEA || kind == 0xFDEC || kind == 0xFDEE || kind == 0xFDF0;
}

QString toLocalPath(const QString& path) {
    return path.startsWith(u"file:"_s, Qt::CaseInsensitive) ? QUrl(path).toLocalFile() : path;
}

// "m_averageMatchAttendanceTotal" -> "Average Match Attendance Total"
QString pretty(QString name) {
    if (name.startsWith(u"m_"_s))
        name = name.mid(2);
    QString out;
    for (int i = 0; i < name.size(); ++i) {
        const QChar c = name.at(i);
        if (c == u'_' || c == u'.') {
            out += u' ';
            continue;
        }
        if (i > 0 && c.isUpper() && !name.at(i - 1).isUpper() && name.at(i - 1) != u'_')
            out += u' ';
        else if (i > 0 && c.isDigit() && !name.at(i - 1).isDigit())
            out += u' ';
        out += i == 0 || (out.endsWith(u' ')) ? c.toUpper() : c;
    }
    return out.simplified();
}

// The roles (preferredRole*): R25Lists::roles() / shortRoles(), 23 of them (league and union).
QString roleName(int role) {
    return R25Lists::roles().value(role, role < 0 ? QString() : u"Role %1"_s.arg(role));
}
QString roleShort(int role) {
    return R25Lists::shortRoles().value(role, role < 0 ? QString() : u"?"_s);
}
const QStringList kStatusReasons = {u"Available"_s, u"Injured"_s, u"Suspended"_s, u"Retired"_s};
const QStringList kLineupRoles = {u"Captain"_s, u"Goal Kicker"_s, u"Play Maker 1"_s, u"Play Maker 2"_s};

// A club's lineups (paClubLineup.m_category): 0 league (17 players), 1 union (23), 2 nines (14). The slots in the
// order of the game's database (defaultdata_clubs: LeagueMatch, UnionMatch, Nines), checked against the career save.
const QStringList kLineupCategories = {u"League"_s, u"Union"_s, u"Nines"_s};
const QStringList kLeagueSlots = {u"Fullback"_s, u"Left Wing"_s, u"Left Centre"_s, u"Right Centre"_s, u"Right Wing"_s,
                                  u"Halfback"_s, u"Five-Eighth"_s, u"Left Prop"_s, u"Hooker"_s, u"Right Prop"_s,
                                  u"Left Second Row"_s, u"Right Second Row"_s, u"Lock"_s};
const QStringList kUnionSlots = {u"Loosehead Prop"_s, u"Hooker"_s, u"Tighthead Prop"_s, u"Left Lock"_s, u"Right Lock"_s,
                                 u"Blindside Flanker"_s, u"Openside Flanker"_s, u"Number Eight"_s, u"Scrum Half"_s,
                                 u"Fly Half"_s, u"Left Wing"_s, u"Inside Centre"_s, u"Outside Centre"_s, u"Right Wing"_s,
                                 u"Fullback"_s};
const QStringList kNinesSlots = {u"Fullback"_s, u"Left Wing"_s, u"Right Wing"_s, u"Halfback"_s, u"Five-Eighth"_s,
                                 u"Left Prop"_s, u"Hooker"_s, u"Left Second Row"_s, u"Right Second Row"_s};
const QStringList& slotNames(int category) {
    return category == 1 ? kUnionSlots : category == 2 ? kNinesSlots : kLeagueSlots;
}
// Generate Best Lineup: the roles (R25Lists::roles() positions) that fit a slot, best first. Starters by the slot
// lists above; the bench after them.
const QList<QList<int>>& slotRoles(int category) {
    static const QList<int> fb{0}, wing{2, 3, 1}, centre{5, 6, 4}, half{10, 8}, five{9, 7}, prop{12, 13, 11},
        hooker{14}, lock{17, 18, 15}, back{22, 16, 21, 20, 19}, flank{21, 20, 19, 22};
    static const QList<QList<int>> league{fb, wing, centre, centre, wing, half, five, prop, hooker, prop, lock, lock, back,
                                          hooker, prop, flank, centre};
    static const QList<QList<int>> rugbyUnion{prop, hooker, prop, lock, lock, flank, flank, back, half, five, wing,
                                              centre, centre, wing, fb, hooker, prop, prop, lock, flank, half, five, centre};
    static const QList<QList<int>> nines{fb, wing, wing, half, five, prop, hooker, lock, lock, prop, flank, centre,
                                         centre, back};
    return category == 1 ? rugbyUnion : category == 2 ? nines : league;
}

// The competitions' logos (ui\logos_competition\large\<name>[.pc].dds), by the save's competition names in lower
// case (none when the blobset doesn't have one by that name).
QString competitionLogoName(const QString& comp) {
    return comp.toLower();
}

// A texture of the loaded blobset ("<path>.pc.dds" or "<path>.dds") for an Image, "" when it doesn't have it.
QString imageUrl(const QString& path) {
    if (const AppOrchestrator* orchestrator = AppOrchestrator::instance())
        for (const char* ext : {".pc.dds", ".dds"}) {
            const QString hash = orchestrator->getHashFromPath(path + QLatin1StringView(ext));
            if (!hash.isEmpty() && hash.toULongLong(nullptr, 16) != 0)
                return u"image://dds_provider/"_s + DdsImageProvider::makeId(hash, 0, {});
        }
    return {};
}

} // namespace

R25SaveEditorManager::R25SaveEditorManager(QObject* parent, bool career) : QObject(parent), m_career(career) {}

quint32 R25SaveEditorManager::fnv(const QByteArray& text) {
    quint32 h = 0x811c9dc5u;
    for (const char c : std::as_const(text)) {
        h ^= static_cast<quint8>(c);
        h *= 0x01000193u;
    }
    return h;
}

QString R25SaveEditorManager::fileName() const {
    return QFileInfo(m_path).fileName();
}

QString R25SaveEditorManager::careerInfo() const {
    if (!m_loaded)
        return {};
    if (!m_career)
        return u"Academy  ·  %1 clubs  ·  %2 players"_s.arg(m_clubs.size()).arg(m_players.size());
    return u"%1 season  ·  %2 clubs  ·  %3 players"_s.arg(m_careerYear).arg(m_clubs.size()).arg(m_players.size());
}

void R25SaveEditorManager::setStatus(bool ok, const QString& text) {
    m_statusOk = ok;
    m_statusText = text;
    emit statusChanged();
}

void R25SaveEditorManager::edited() {
    if (m_rawBatch) {   // Raw Databases: once, after the whole table.
        m_rawEdited = true;
        return;
    }
    ++m_revision;
    emit revisionChanged();
    if (!m_unsaved) {
        m_unsaved = true;
        emit unsavedChangesChanged();
    }
}

// =================================================================================================================
// Loading / saving
// =================================================================================================================

QString R25SaveEditorManager::defaultFolder() const {
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return QDir(home).filePath(m_career ? u"Saved Games/Rugby 25/Career000"_s : u"Saved Games/Rugby 25/Profile"_s);
}

QString R25SaveEditorManager::defaultFile() const {
    return QDir(defaultFolder()).filePath(m_career ? u"CareerData.SAV"_s : u"AcademyData000.SAV"_s);
}

bool R25SaveEditorManager::load(const QString& pathOrUrl) {
    QString path = toLocalPath(pathOrUrl);
    if (path.isEmpty())
        path = defaultFile();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setStatus(false, u"Could not open %1: %2"_s.arg(QDir::toNativeSeparators(path), file.errorString()));
        return false;
    }
    const Rl26Save::File f = Rl26Save::decode(file.readAll());
    if (!f.ok) {
        setStatus(false, u"%1 isn't a Rugby 25 save (%2)."_s.arg(QFileInfo(path).fileName(), f.error));
        return false;
    }
    const QByteArray before = m_data;
    const QString pathBefore = m_path;
    m_version = f.version;
    m_sizeBias = f.sizeBias;
    m_checksumOk = f.checksumOk;
    m_path = path;
    if (!loadDecoded(f.data)) {
        m_path = pathBefore;
        if (!before.isEmpty())
            loadDecoded(before);
        return false;
    }
    setStatus(true, u"Loaded %1: %2"_s.arg(QFileInfo(path).fileName(), careerInfo()));
    return true;
}

bool R25SaveEditorManager::loadDecoded(const QByteArray& decoded) {
    m_data = decoded;
    if (!parse()) {
        m_loaded = false;
        emit loadedChanged();
        return false;
    }
    index();
    buildDefs();
    buildStages();
    m_loaded = true;
    m_unsaved = false;
    ++m_revision;
    emit loadedChanged();
    emit unsavedChangesChanged();
    emit revisionChanged();
    if (m_path.isEmpty())
        setStatus(true, careerInfo());
    return true;
}

bool R25SaveEditorManager::save() {
    return m_loaded && saveAs(m_path);
}

bool R25SaveEditorManager::saveAs(const QString& pathOrUrl) {
    if (!m_loaded)
        return false;
    const QString path = toLocalPath(pathOrUrl);
    // A backup of the game's file the first time it's overwritten (CareerData.SAV.bak / AcademyData000.SAV.bak).
    if (QFileInfo(path).isFile() && !QFileInfo::exists(path + u".bak"_s))
        QFile::copy(path, path + u".bak"_s);
    const QByteArray bytes = Rl26Save::encode(m_data, m_version, m_sizeBias);
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) {
        setStatus(false, u"Could not write %1: %2"_s.arg(QDir::toNativeSeparators(path), out.errorString()));
        return false;
    }
    m_path = path;
    m_unsaved = false;
    emit unsavedChangesChanged();
    emit loadedChanged();
    setStatus(true, u"Saved %1."_s.arg(QDir::toNativeSeparators(path)));
    return true;
}

QString R25SaveEditorManager::exportDecoded(const QString& pathOrUrl) const {
    QFile out(toLocalPath(pathOrUrl));
    if (!out.open(QIODevice::WriteOnly) || out.write(m_data) != m_data.size())
        return out.errorString();
    return {};
}

// The type table: u32 magic, u16 version, u16 types; per type u32 hash + u16 index; per type u16 members, u32 size,
// per member u32 hash, u32 offset, u16 kind, u16 count. The root object's bytes follow.
bool R25SaveEditorManager::parse() {
    m_types.clear();
    const auto u16 = [this](qsizetype at) { return qFromLittleEndian<quint16>(reinterpret_cast<const uchar*>(m_data.constData()) + at); };
    const auto u32 = [this](qsizetype at) { return qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(m_data.constData()) + at); };
    if (m_data.size() < 8 || u32(0) != kMagic) {
        setStatus(false, m_career ? u"This isn't a Rugby 25 career save (no paSerial data)."_s
                                  : u"This isn't a Rugby 25 Academy save (no paSerial data)."_s);
        return false;
    }
    const int count = u16(6);
    qsizetype p = 8 + 6 * qsizetype(count);
    for (int t = 0; t < count; ++t) {
        if (p + 6 > m_data.size())
            return false;
        Type type;
        const int members = u16(p);
        type.size = u32(p + 2);
        p += 6;
        if (p + 12 * qsizetype(members) > m_data.size())
            return false;
        for (int m = 0; m < members; ++m, p += 12) {
            Member mem;
            mem.hash = u32(p);
            mem.off = u32(p + 4);
            mem.kind = u16(p + 8);
            mem.count = u16(p + 10);
            mem.name = nameTable().value(mem.hash);
            if (mem.kind < count) {
                mem.type = mem.kind;
                mem.size = 0;   // Set below (the type may come later).
            } else {
                mem.size = builtinSize(mem.kind);
            }
            type.byHash.insert(mem.hash, int(type.members.size()));
            type.members << mem;
        }
        m_types << type;
    }
    for (Type& t : m_types)
        for (Member& m : t.members)
            if (m.type >= 0)
                m.size = int(m_types.at(m.type).size);
    m_rootAt = p;
    m_root = -1;
    for (int t = 0; t < m_types.size(); ++t)
        if (qsizetype(m_types.at(t).size) == m_data.size() - p) {
            m_root = t;
            break;
        }
    if (m_root < 0) {
        setStatus(false, u"The save's data doesn't match its type table."_s);
        return false;
    }
    return true;
}

const R25SaveEditorManager::Member* R25SaveEditorManager::member(int type, quint32 hash) const {
    if (type < 0 || type >= m_types.size())
        return nullptr;
    const auto it = m_types.at(type).byHash.constFind(hash);
    return it == m_types.at(type).byHash.constEnd() ? nullptr : &m_types.at(type).members.at(it.value());
}

const R25SaveEditorManager::Member* R25SaveEditorManager::member(int type, const QString& name) const {
    if (const Member* m = member(type, fnv(name.toLatin1())))
        return m;
    // Members named from the game's database (not by their hash).
    if (type >= 0 && type < m_types.size())
        for (const auto& mList = m_types.at(type).members; const Member& m : mList)
            if (m.name == name)
                return &m;
    return nullptr;
}

R25SaveEditorManager::Ref R25SaveEditorManager::child(const Ref& parent, const QString& token) const {
    if (!parent.ok() || parent.type < 0)
        return {};
    QString name = token;
    int index = 0;
    if (const int hashAt = int(name.indexOf(u'#')); hashAt > 0) {
        index = QStringView(name).mid(hashAt + 1).toInt();
        name = name.left(hashAt);
    }
    const Member* m = name.startsWith(u'@') ? member(parent.type, QStringView(name).mid(1).toUInt(nullptr, 16)) : member(parent.type, name);
    if (!m || index < 0 || index >= qMax<int>(1, m->count))
        return {};
    Ref r;
    r.type = m->type;
    r.size = m->size;
    r.count = m->type >= 0 ? m->count : m->count;
    r.kind = m->kind;
    r.at = parent.at + m->off + qsizetype(index) * (m->type >= 0 ? m->size : 0);
    if (m->type >= 0 && token.contains(u'#'))
        r.count = 1;   // One element of an array of objects; without "#n", the array (its first element, its length).
    return r;
}

R25SaveEditorManager::Ref R25SaveEditorManager::resolve(const Ref& from, const QString& path) const {
    // Some members' names have a dot ("primaryRGBColour.r"): a token that isn't a member is joined with the next.
    Ref r = from;
    const QStringList tokens = path.split(u'.', Qt::SkipEmptyParts);
    for (int i = 0; i < tokens.size(); ++i) {
        QString token = tokens.at(i);
        Ref next = child(r, token);
        while (!next.ok() && i + 1 < tokens.size()) {
            token += u'.' + tokens.at(++i);
            next = child(r, token);
        }
        if (!next.ok())
            return {};
        r = next;
    }
    return r;
}

qint64 R25SaveEditorManager::readInt(qsizetype at, int size, bool isSigned) const {
    if (at < 0 || at + size > m_data.size())
        return 0;
    quint64 v = 0;
    for (int i = size - 1; i >= 0; --i)
        v = (v << 8) | static_cast<quint8>(m_data.at(at + i));
    if (isSigned && size < 8 && (v & (quint64(1) << (size * 8 - 1))))
        v |= ~quint64(0) << (size * 8);
    return static_cast<qint64>(v);
}

void R25SaveEditorManager::writeInt(qsizetype at, int size, qint64 value) {
    if (at < 0 || at + size > m_data.size())
        return;
    for (int i = 0; i < size; ++i)
        m_data[at + i] = static_cast<char>((quint64(value) >> (8 * i)) & 0xFF);
}

float R25SaveEditorManager::readFloat(qsizetype at) const {
    const quint32 bits = static_cast<quint32>(readInt(at, 4));
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

QString R25SaveEditorManager::readText(qsizetype at, int size) const {
    if (at < 0 || at + size > m_data.size())
        return {};
    const QByteArray raw = m_data.mid(at, size);
    const int end = int(raw.indexOf('\0'));
    // Rugby 25 keeps its text in UTF-8 ("Montpellier H\xc3\xa9rault Rugby").
    return QString::fromUtf8(end < 0 ? raw : raw.left(end));
}

void R25SaveEditorManager::writeText(qsizetype at, int size, const QString& text) {
    if (at < 0 || at + size > m_data.size() || size <= 0)
        return;
    // UTF-8, cut to fit (with the terminator) at a character's start.
    QByteArray bytes = text.toUtf8();
    if (bytes.size() > size - 1) {
        qsizetype cut = size - 1;
        while (cut > 0 && (uchar(bytes.at(cut)) & 0xC0) == 0x80)
            --cut;
        bytes.truncate(cut);
    }
    for (int i = 0; i < size; ++i)
        m_data[at + i] = i < bytes.size() ? bytes.at(i) : '\0';
}

// The records. Academy: m_clubs / m_players (a u16 count, then the paClub / paPlayer slots). Career: root's matches
// (m_matchPoolCount, then the fixture slots), baseSchema.m_clubs (clubDatabaseCount, then 338 slots) and
// baseSchema.m_players (playerDatabaseCount, then 18590 slots).
void R25SaveEditorManager::index() {
    const Ref root = rootRef();
    m_clubs.clear();
    m_players.clear();
    m_clubById.clear();
    m_playerById.clear();
    m_matchArray = {};
    m_matchCount = 0;
    m_matchSize = 0;

    // The array of a database: its count member and its array member (the unnamed one in the Academy).
    const auto table = [this](const Ref& db, const QString& countName, quint32 arrayHash, Ref* array, int* count) {
        *array = child(db, u"@%1"_s.arg(arrayHash, 8, 16, QChar(u'0')));
        const Member* m = member(db.type, arrayHash);
        const Ref c = child(db, countName);
        *count = m && c.ok() ? qMin<int>(int(readInt(c.at, 2)), m->count) : 0;
    };

    if (m_career) {
        m_matchArray = child(root, u"@cd149852"_s);
        if (const Member* matches = member(root.type, 0xcd149852u))
            m_matchArray.count = matches->count;   // child() gives one element; the array's length.
        m_matchCount = int(readInt(child(root, u"m_matchPoolCount"_s).at, 2));
        m_matchSize = m_matchArray.size;
    }

    int clubCount = 0;
    if (m_career)
        table(resolve(root, u"baseSchema.m_clubs"_s), u"clubDatabaseCount"_s, 0x6568e3a6u, &m_clubArray, &clubCount);
    else
        table(resolve(root, u"m_clubs"_s), u"@af4abb57"_s, 0x79564b8eu, &m_clubArray, &clubCount);
    m_clubSize = m_clubArray.size;
    for (int i = 0; m_clubArray.ok() && i < clubCount; ++i) {
        const qsizetype at = m_clubArray.at + qsizetype(i) * m_clubSize;
        m_clubById.insert(int(readInt(resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"id"_s).at, 4)), int(m_clubs.size()));
        m_clubs << at;
    }

    int playerCount = 0;
    if (m_career)
        table(resolve(root, u"baseSchema.m_players"_s), u"playerDatabaseCount"_s, 0xb9c6b413u, &m_playerArray, &playerCount);
    else
        table(resolve(root, u"m_players"_s), u"@af4abb57"_s, 0x79564b8eu, &m_playerArray, &playerCount);
    m_playerSize = m_playerArray.size;
    for (int i = 0; m_playerArray.ok() && i < playerCount; ++i) {
        const qsizetype at = m_playerArray.at + qsizetype(i) * m_playerSize;
        m_playerById.insert(int(readInt(resolve({at, m_playerArray.type, 0, 1, 0}, playerPrefix() + u"m_id"_s).at, 4)), int(m_players.size()));
        m_players << at;
    }
    m_careerYear = m_career ? int(readInt(resolve(root, u"m_date.year"_s).at, 2)) : 0;
    if (m_career && m_careerYear < 1900)
        m_careerYear = 2025;
}

// =================================================================================================================
// Field definitions (paths from the record, resolved once)
// =================================================================================================================

void R25SaveEditorManager::buildDefs() {
    m_playerDefs.clear();
    m_teamDefs.clear();
    m_careerDefs.clear();
    const auto add = [this](QList<FieldDef>& list, const Ref& base, const QString& key, const QString& label, const QString& group,
                            const QString& path, const QString& kind, const QString& choiceList = {}, int min = 0, int max = 0,
                            bool slider = false, bool readOnly = false) {
        const Ref r = resolve(base, path);
        if (!r.ok())
            return;
        FieldDef d;
        d.key = key;
        d.label = label;
        d.group = group;
        d.path = path;
        d.kind = kind;
        d.list = choiceList;
        d.min = min;
        d.max = max;
        d.slider = slider;
        d.readOnly = readOnly;
        d.rel = r.at - base.at;
        d.size = r.type >= 0 ? r.size : r.size * r.count;
        d.elemKind = r.kind;
        if (kind == u"text"_s && max == 0)
            d.max = qMax(0, d.size - 1);   // The text box's maximum length (the save keeps a terminator).
        if (kind == u"number"_s && max == 0)
            d.max = d.size >= 4 ? 2147483647 : int((qint64(1) << (8 * d.size)) - 1);
        list << d;
    };

    // --- Players ------------------------------------------------------------------------------------------------
    if (!m_players.isEmpty()) {
        const Ref p{m_players.first(), m_playerArray.type, 0, 1, 0};
        const QString pl = playerPrefix();
        const QString id = pl + u"m_identity.base."_s;
        add(m_playerDefs, p, u"firstname"_s, u"First Name"_s, u"Name"_s, id + u"firstname"_s, u"text"_s);
        add(m_playerDefs, p, u"surname"_s, u"Surname"_s, u"Name"_s, id + u"surname"_s, u"text"_s);
        add(m_playerDefs, p, u"shirtName"_s, u"Shirt Name"_s, u"Name"_s, id + u"shirtName"_s, u"text"_s);
        add(m_playerDefs, p, u"commentaryNameHash"_s, u"Commentary Name"_s, u"Name"_s, id + u"commentaryNameHash"_s, u"choice"_s, u"#surnames"_s);
        add(m_playerDefs, p, u"voice"_s, u"Voice"_s, u"Name"_s, id + u"voice"_s, u"number"_s, {}, 0, 15);
        add(m_playerDefs, p, u"sex"_s, u"Sex"_s, u"Details"_s, id + u"sex"_s, u"choice"_s, u"sex"_s);
        add(m_playerDefs, p, u"age"_s, u"Age"_s, u"Details"_s, id + u"age"_s, u"number"_s, {}, 0, 99);
        add(m_playerDefs, p, u"birthDay"_s, u"Birth Day"_s, u"Details"_s, id + u"birthDay"_s, u"number"_s, {}, 1, 31);
        add(m_playerDefs, p, u"birthMonth"_s, u"Birth Month"_s, u"Details"_s, id + u"birthMonth"_s, u"number"_s, {}, 1, 12);
        add(m_playerDefs, p, u"birthYear"_s, u"Birth Year"_s, u"Details"_s, id + u"birthYear"_s, u"number"_s, {}, 1900, 2100);
        add(m_playerDefs, p, u"shirtNumber"_s, u"Shirt Number"_s, u"Details"_s, id + u"shirtNumber"_s, u"number"_s, {}, 0, 99);
        add(m_playerDefs, p, u"rightHanded"_s, u"Right Handed"_s, u"Details"_s, id + u"rightHanded"_s, u"bool"_s);
        add(m_playerDefs, p, u"rightFooted"_s, u"Right Footed"_s, u"Details"_s, id + u"rightFooted"_s, u"bool"_s);
        add(m_playerDefs, p, u"conversionStyle"_s, u"Conversion Style"_s, u"Details"_s, id + u"conversionStyle"_s, u"choice"_s, u"conversionStyles"_s);
        add(m_playerDefs, p, u"contractExpiry"_s, u"Contract Expiry"_s, u"Details"_s, id + u"contractExpiry"_s, u"number"_s, {}, 0, 2100);

        if (m_career) {
            add(m_playerDefs, p, u"attributes.form"_s, u"Form"_s, u"Career"_s, u"form"_s, u"number"_s, {}, 0, 100, true);
            add(m_playerDefs, p, u"popularity"_s, u"Popularity"_s, u"Career"_s, u"popularity"_s, u"number"_s, {}, 0, 65535);
            add(m_playerDefs, p, u"loyalty"_s, u"Loyalty"_s, u"Career"_s, u"m_loyalty"_s, u"number"_s, {}, 0, 100);
            add(m_playerDefs, p, u"fatigue"_s, u"Fatigue"_s, u"Career"_s, u"m_fatigue"_s, u"float"_s, {}, 0, 100);
            add(m_playerDefs, p, u"points"_s, u"Points"_s, u"Career"_s, u"points"_s, u"number"_s);
            add(m_playerDefs, p, u"baseRating"_s, u"Base Rating"_s, u"Career"_s, u"m_baseRating"_s, u"number"_s, {}, 0, 99);
            add(m_playerDefs, p, u"potentialRating"_s, u"Potential Rating"_s, u"Career"_s, u"m_potentialRating"_s, u"number"_s, {}, 0, 99);
            add(m_playerDefs, p, u"initialSelectionBoost"_s, u"Initial Selection Boost"_s, u"Career"_s, u"m_initialSelectionBoost"_s, u"number"_s, {}, -128, 127);
            add(m_playerDefs, p, u"contractExpires"_s, u"Contract Expires (end of)"_s, u"Career"_s, u"m_contract.expiresAtEndOfYear"_s, u"number"_s, {}, 2000, 2100);
            add(m_playerDefs, p, u"contractAmount"_s, u"Contract (per year)"_s, u"Career"_s, u"m_contract.amountPerYear"_s, u"number"_s);
            add(m_playerDefs, p, u"feederClubId"_s, u"Feeder Club"_s, u"Career"_s, u"feederClubId"_s, u"choice"_s, u"@clubs"_s);
            add(m_playerDefs, p, u"peakYear"_s, u"Peak (year)"_s, u"Career"_s, u"m_peakDate.year"_s, u"number"_s, {}, 0, 2200);
            add(m_playerDefs, p, u"declineYear"_s, u"Decline (year)"_s, u"Career"_s, u"m_declineDate.year"_s, u"number"_s, {}, 0, 2200);
            add(m_playerDefs, p, u"endYear"_s, u"Career End (year)"_s, u"Career"_s, u"m_endDate.year"_s, u"number"_s, {}, 0, 2200);
        }

        add(m_playerDefs, p, u"preferredRolePrimary"_s, u"Primary Role"_s, u"Roles"_s, id + u"preferredRolePrimary"_s, u"choice"_s, u"roles"_s);
        add(m_playerDefs, p, u"preferredRoleSecondary"_s, u"Secondary Role"_s, u"Roles"_s, id + u"preferredRoleSecondary"_s, u"choice"_s, u"roles"_s);
        add(m_playerDefs, p, u"preferredRoleTertiary"_s, u"Tertiary Role"_s, u"Roles"_s, id + u"preferredRoleTertiary"_s, u"choice"_s, u"roles"_s);

        add(m_playerDefs, p, u"countryOfBirth"_s, u"Country Of Birth"_s, u"Representative"_s, id + u"countryOfBirth"_s, u"choice"_s, u"countries"_s);
        add(m_playerDefs, p, u"representativeCountry"_s, u"Representative Country"_s, u"Representative"_s, id + u"representativeCountry"_s, u"choice"_s, u"countries"_s);
        // (State of Origin, City vs Country and All Stars are league teams: Rugby 25 doesn't use them.)
        add(m_playerDefs, p, u"isWorldCup"_s, u"World Cup Player"_s, u"Representative"_s, id + u"isWorldCup"_s, u"bool"_s);

        add(m_playerDefs, p, u"id"_s, u"Player Id"_s, u"Record"_s, pl + u"m_id"_s, u"number"_s, {}, 0, 0, false, true);
        if (m_career)
            add(m_playerDefs, p, u"academyId"_s, u"Academy / Database Id"_s, u"Record"_s, u"academyPlayerId"_s, u"number"_s, {}, 0, 0, false, true);
        add(m_playerDefs, p, u"linkId"_s, u"Linked Player Id"_s, u"Record"_s, pl + u"m_linkId"_s, u"number"_s);
        add(m_playerDefs, p, u"flags"_s, u"Flags"_s, u"Record"_s, pl + u"m_flags"_s, u"number"_s, {}, 0, 255);
        add(m_playerDefs, p, u"ranking"_s, u"Ranking"_s, u"Record"_s, pl + u"m_ranking"_s, u"number"_s, {}, 0, 65535);
        add(m_playerDefs, p, u"photogrammetryStatus"_s, u"Photogrammetry Status"_s, u"Record"_s, id + u"photogrammetryStatus"_s, u"choice"_s, u"photogrammetry"_s);

        // Attributes and skills (the game's design/characters attributemap / skillmap; limits as there).
        const QString at = pl + u"m_attributes.base."_s;
        add(m_playerDefs, p, u"height"_s, u"Height (cm)"_s, u"Attributes"_s, at + u"height"_s, u"number"_s, {}, 140, 220);
        add(m_playerDefs, p, u"weight"_s, u"Weight (kg)"_s, u"Attributes"_s, at + u"weight"_s, u"number"_s, {}, 40, 190);
        add(m_playerDefs, p, u"movementProfile"_s, u"Movement Profile"_s, u"Attributes"_s, at + u"movementProfile"_s, u"choice"_s, u"movementProfiles"_s);
        add(m_playerDefs, p, u"temperament"_s, u"Temperament"_s, u"Attributes"_s, at + u"temperament"_s, u"choice"_s, u"temperaments"_s);
        for (const char* a : {"reputation", "fitness", "strength", "agility", "acceleration", "sprintSpeed", "balance",
                              "stamina", "focus", "discipline", "leadership", "determination"})
            add(m_playerDefs, p, QString::fromLatin1(a), pretty(QString::fromLatin1(a)), u"Attributes"_s,
                at + QString::fromLatin1(a), u"number"_s, {}, 0, 99, true);
        const QList<QPair<QString, QStringList>> skills = {
            {u"Contact"_s, {u"tackling"_s, u"breakTackle"_s, u"fending"_s, u"rucking"_s, u"scrummaging"_s, u"jackal"_s}},
            {u"Handling"_s, {u"passing"_s, u"offload"_s, u"aerialSkills"_s, u"intercepting"_s, u"evasion"_s}},
            {u"Kicking"_s, {u"kickingAccuracy"_s, u"kickingPower"_s, u"goalKicking"_s, u"toePoke"_s}}};
        for (const auto& [group, names] : std::as_const(skills))
            for (const QString& s : std::as_const(names))
                add(m_playerDefs, p, s, pretty(s), group, pl + u"m_skills."_s + s, u"number"_s, {}, 0, 99, true);

        // Career statistics: domestic and international (paPlayerCareerStats). The ones no name is known for by
        // their place in the record.
        for (const auto& [path, group, keyPrefix] : {std::tuple{u"m_domesticCareerStats.base"_s, u"Domestic Career Stats"_s, u"stat."_s},
                                                     std::tuple{u"m_internationalCareerStats.base"_s, u"International Career Stats"_s, u"istat."_s}}) {
            const Ref stats = resolve(p, pl + path);
            if (!stats.ok() || stats.type < 0)
                continue;
            QList<Member> statMembers = m_types.at(stats.type).members;
            std::sort(statMembers.begin(), statMembers.end(), [](const Member& a, const Member& b) { return a.off < b.off; });
            for (const Member& m : std::as_const(statMembers)) {
                const QString token = m.name.isEmpty() ? u"@%1"_s.arg(m.hash, 8, 16, QChar(u'0')) : m.name;
                const QString label = m.name.isEmpty() || m.name.startsWith(u"otherStat"_s)
                                          ? u"Stat at +0x%1 (not identified)"_s.arg(QString::number(m.off, 16).toUpper().rightJustified(2, u'0'))
                                          : pretty(m.name);
                add(m_playerDefs, p, keyPrefix + token, label, group, pl + path + u'.' + token, u"number"_s);
            }
        }
    }

    // --- Teams -------------------------------------------------------------------------------------------------
    if (!m_clubs.isEmpty()) {
        const Ref c{m_clubs.first(), m_clubArray.type, 0, 1, 0};
        const QString cl = clubPrefix();
        const QString b = cl + u"m_identity.base."_s;
        add(m_teamDefs, c, u"fullName"_s, u"Full Name"_s, u"Names"_s, b + u"fullName"_s, u"text"_s);
        add(m_teamDefs, c, u"shortName"_s, u"Short Name"_s, u"Names"_s, b + u"shortName"_s, u"text"_s);
        add(m_teamDefs, c, u"nickname"_s, u"Nickname"_s, u"Names"_s, b + u"nickname"_s, u"text"_s);
        add(m_teamDefs, c, u"hudName"_s, u"Abbreviation"_s, u"Names"_s, b + u"hudName"_s, u"text"_s);
        add(m_teamDefs, c, u"shirtName"_s, u"Shirt Name"_s, u"Names"_s, b + u"shirtName"_s, u"text"_s);
        add(m_teamDefs, c, u"sex"_s, u"Women's Team"_s, u"Details"_s, b + u"sex"_s, u"bool"_s);
        add(m_teamDefs, c, u"clubType"_s, u"Club Type"_s, u"Details"_s, b + u"clubType"_s, u"choice"_s, u"clubTypes"_s);
        add(m_teamDefs, c, u"affiliations"_s, u"Affiliation"_s, u"Details"_s, b + u"affiliation"_s, u"choice"_s, u"affiliations"_s);
        add(m_teamDefs, c, u"supporters"_s, u"Supporters"_s, u"Details"_s, b + u"supporters"_s, u"number"_s);
        add(m_teamDefs, c, u"alternateNumbering"_s, u"Alternate Numbering"_s, u"Details"_s, b + u"alternateNumbering"_s, u"bool"_s);
        add(m_teamDefs, c, u"isWorldCup"_s, u"World Cup Team"_s, u"Details"_s, b + u"isWorldCup"_s, u"bool"_s);
        // The emblem: its position in logos.txt (the game's ClubIcons list).
        add(m_teamDefs, c, u"logoNumber"_s, u"Logo"_s, u"Details"_s, cl + u"m_identity.m_decalIdOrIcon.m_iconIndex"_s, u"choice"_s, u"@logos"_s);
        // A custom logo (Decals\\DecalData.SAV) when it isn't 0.
        add(m_teamDefs, c, u"decalId"_s, u"Custom Logo"_s, u"Details"_s, cl + u"m_identity.m_decalIdOrIcon.m_decalId"_s, u"choice"_s, u"@decals"_s);
        add(m_teamDefs, c, u"showUniformEmblemDecals"_s, u"Show Emblem On Uniforms"_s, u"Details"_s, cl + u"m_identity.m_showUniformEmblemDecals"_s, u"bool"_s);
        add(m_teamDefs, c, u"commentaryTeamHash"_s, u"Commentary Team"_s, u"Commentary"_s, b + u"commentaryTeamHash"_s, u"choice"_s, u"#teams"_s);
        add(m_teamDefs, c, u"commentaryColour"_s, u"Commentary Colour"_s, u"Commentary"_s, cl + u"m_identity.m_commentaryColour"_s, u"number"_s, {}, 0, 255);
        add(m_teamDefs, c, u"primaryRGBColour"_s, u"Primary Colour"_s, u"Colours"_s, b + u"primaryRGBColour.r"_s, u"colour"_s);
        add(m_teamDefs, c, u"secondaryRGBColour"_s, u"Secondary Colour"_s, u"Colours"_s, b + u"secondaryRGBColour.r"_s, u"colour"_s);
        add(m_teamDefs, c, u"hudTextRGBColour"_s, u"HUD Text Colour"_s, u"Colours"_s, b + u"hudTextRGBColour.r"_s, u"colour"_s);
        add(m_teamDefs, c, u"id"_s, u"Club Id"_s, u"Record"_s, cl + u"id"_s, u"number"_s, {}, 0, 0, false, true);
        if (m_career)
            add(m_teamDefs, c, u"academyId"_s, u"Academy / Database Id"_s, u"Record"_s, u"m_academyClubId"_s, u"number"_s, {}, 0, 0, false, true);
        add(m_teamDefs, c, u"linkedClubId"_s, u"Linked Club Id"_s, u"Record"_s, cl + u"m_linkedClubId"_s, u"number"_s);
        add(m_teamDefs, c, u"coachId"_s, u"Coach Id"_s, u"Record"_s, cl + u"coachId"_s, u"number"_s);
        if (m_career) {
            add(m_teamDefs, c, u"tier"_s, u"Tier"_s, u"Record"_s, u"m_tier"_s, u"number"_s, {}, 0, 255);
            add(m_teamDefs, c, u"worldRanking"_s, u"World Ranking (internationals)"_s, u"Record"_s, u"m_worldRankingForInternationalClubs"_s, u"float"_s, {}, 0, 1000);
            add(m_teamDefs, c, u"gamesWithoutCharge"_s, u"Games Without A Charge"_s, u"Record"_s, u"m_gamesWithoutCharge"_s, u"number"_s);
            add(m_teamDefs, c, u"gamesWithoutInjury"_s, u"Games Without An Injury"_s, u"Record"_s, u"m_gamesWithoutInjury"_s, u"number"_s);
        }
        // (Feeder / fed from clubs: Rugby 25 doesn't use them.)
        add(m_teamDefs, c, u"homeGroundCount"_s, u"Home Grounds"_s, u"Stadiums"_s, b + u"homeGroundCount"_s, u"number"_s, {}, 0, 3);
        for (int g = 0; g < 4; ++g) {
            const QString group = g < 3 ? u"Stadium %1"_s.arg(g + 1) : u"Grand Final Ground"_s;
            const QString base = g < 3 ? b + u"homeGrounds#%1."_s.arg(g) : b + u"homeGroundFinal."_s;
            const QString key = g < 3 ? u"homeGrounds#%1:"_s.arg(g) : u"homeGroundFinal:"_s;
            add(m_teamDefs, c, key + u"stadium"_s, u"Stadium"_s, group, base + u"stadium"_s, u"choice"_s, u"stadiums"_s);
            add(m_teamDefs, c, key + u"wantCustomName"_s, u"Custom Name"_s, group, base + u"wantCustomName"_s, u"bool"_s);
            add(m_teamDefs, c, key + u"customName"_s, u"Name"_s, group, base + u"customName"_s, u"text"_s);
            add(m_teamDefs, c, key + u"isOnDisk"_s, u"On Disk"_s, group, base + u"isOnDisk"_s, u"bool"_s);
            // The custom stadium (Levels\\LevelData.SAV) it uses: its level id, 0xFFFFFFFF = none.
            add(m_teamDefs, c, key + u"stadiumId"_s, u"Custom Stadium"_s, group, base + u"stadiumId"_s, u"choice"_s, u"@levels"_s);
            add(m_teamDefs, c, key + u"weatherZone"_s, u"Weather Zone"_s, group, base + u"weatherZone"_s, u"number"_s, {}, 0, 255);
            add(m_teamDefs, c, key + u"stadiumSharingId"_s, u"Stadium Sharing Id"_s, group, base + u"stadiumSharingId"_s, u"big"_s);
        }
    }

    if (!m_career)
        return;

    // --- Career settings (from the root) -------------------------------------------------------------------------
    const Ref root = rootRef();
    const auto addAll = [&](const QString& path, const QString& group, const QString& prefix) {
        const Ref r = resolve(root, path);
        if (!r.ok() || r.type < 0)
            return;
        for (const auto& mList = m_types.at(r.type).members; const Member& m : mList) {
            if (m.name.isEmpty() || m.type >= 0 || (m.count > 1 && m.kind != 0xFDEB))
                continue;
            const QString kind = m.kind == 0xFDE8 ? u"bool"_s : m.kind == 0xFDF2 ? u"float"_s
                               : (m.count > 1 ? u"text"_s : u"number"_s);
            add(m_careerDefs, root, prefix + m.name, pretty(m.name), group, path + u'.' + m.name, kind);
        }
    };
    add(m_careerDefs, root, u"date.year"_s, u"Year"_s, u"Career"_s, u"m_date.year"_s, u"number"_s, {}, 1900, 2200);
    add(m_careerDefs, root, u"date.month"_s, u"Month"_s, u"Career"_s, u"m_date.month"_s, u"number"_s, {}, 1, 12);
    add(m_careerDefs, root, u"date.day"_s, u"Day"_s, u"Career"_s, u"m_date.day"_s, u"number"_s, {}, 1, 31);
    add(m_careerDefs, root, u"haveStartedYear"_s, u"Year Started"_s, u"Career"_s, u"m_haveStartedYear"_s, u"bool"_s);
    add(m_careerDefs, root, u"haveEndedYear"_s, u"Year Ended"_s, u"Career"_s, u"m_haveEndedYear"_s, u"bool"_s);
    add(m_careerDefs, root, u"svr"_s, u"SVR"_s, u"Career"_s, u"m_svr.svr"_s, u"float"_s, {}, -100000, 100000);
    // The game's career settings (career_settings.lua): the half length in minutes, and EDifficulty values (0
    // Easiest ... 4 Hardest) for the match difficulty, the coach recruiting (Always Get Your Player = Easiest,
    // Realistic = Hard) and the injuries (None = Easiest, Reduced = Easy, Realistic = Medium).
    {
        const QString s = u"baseSchema.m_settings."_s;
        const QString g = u"Match Settings"_s;
        add(m_careerDefs, root, u"settings.halfLength2"_s, u"Half Length"_s, g, s + u"halfLength2"_s, u"choice"_s, u"@halfLength"_s);
        add(m_careerDefs, root, u"settings.matchDifficulty"_s, u"Match Difficulty"_s, g, s + u"matchDifficulty"_s, u"choice"_s, u"@difficulty"_s);
        add(m_careerDefs, root, u"settings.recruitingDifficulty"_s, u"Coach Recruiting Difficulty"_s, g, s + u"recruitingDifficulty"_s, u"choice"_s, u"@recruiting"_s);
        add(m_careerDefs, root, u"settings.injuries"_s, u"Injuries"_s, g, s + u"injuries"_s, u"choice"_s, u"@injuries"_s);
        add(m_careerDefs, root, u"settings.salaryCapEnforced"_s, u"Salary Cap Enforced"_s, g, s + u"salaryCapEnforced"_s, u"bool"_s);
    }
    Q_UNUSED(addAll);
    add(m_careerDefs, root, u"user.spendingMoney"_s, u"Spending Money"_s, u"Money"_s, u"baseSchema.m_user.m_spendingMoney"_s, u"number"_s);
    add(m_careerDefs, root, u"user.earnt"_s, u"Money Earnt As A Player"_s, u"Money"_s, u"baseSchema.m_user.m_spendingMoneyEarntAsPlayerTotal"_s, u"number"_s);
    const int settingsEnd = int(m_careerDefs.size());
    add(m_careerDefs, root, u"user.isPlayer"_s, u"Player Career"_s, u"Career Team"_s, u"baseSchema.m_user.m_isPlayer"_s, u"bool"_s);
    add(m_careerDefs, root, u"user.coachClubId"_s, u"Club"_s, u"Career Team"_s, u"baseSchema.m_user.m_coachClubId"_s, u"choice"_s, u"@clubs"_s);
    add(m_careerDefs, root, u"user.lossesThisSeason"_s, u"Losses This Season"_s, u"Career Team"_s, u"baseSchema.m_user.m_lossesThisSeason"_s, u"number"_s);
    add(m_careerDefs, root, u"user.championshipWins"_s, u"Championship Wins"_s, u"Career Team"_s, u"baseSchema.m_user.m_championshipWinsCount"_s, u"number"_s);
    add(m_careerDefs, root, u"user.coachedInternationally"_s, u"Has Coached Internationally"_s, u"Career Team"_s, u"baseSchema.m_user.m_hasCoachedInternationally"_s, u"bool"_s);
    add(m_careerDefs, root, u"user.firstname"_s, u"Manager First Name"_s, u"Career Team"_s, u"baseSchema.m_user.m_managerProfile.firstname"_s, u"text"_s);
    add(m_careerDefs, root, u"user.surname"_s, u"Manager Surname"_s, u"Career Team"_s, u"baseSchema.m_user.m_managerProfile.surname"_s, u"text"_s);
    add(m_careerDefs, root, u"user.playerId"_s, u"Player"_s, u"Career Player"_s, u"baseSchema.m_user.m_playerId"_s, u"choice"_s, u"@players"_s);
    add(m_careerDefs, root, u"user.motm"_s, u"Man Of The Match"_s, u"Career Player"_s, u"baseSchema.m_user.m_playerTimesManOfTheMatch"_s, u"number"_s);
    add(m_careerDefs, root, u"user.motmSeason"_s, u"Man Of The Match This Season"_s, u"Career Player"_s, u"baseSchema.m_user.m_playerTimesManOfTheMatchThisSeason"_s, u"number"_s);
    add(m_careerDefs, root, u"user.yearsAtClub"_s, u"Years At Current Club"_s, u"Career Player"_s, u"baseSchema.m_user.m_playerYearsAtCurrentClub"_s, u"number"_s, {}, -128, 127);
    for (int i = settingsEnd; i < m_careerDefs.size(); ++i)
        m_careerDefs[i].path.prepend(u"#1|"_s);   // Page 1 (Selection).
}

const R25SaveEditorManager::FieldDef* R25SaveEditorManager::playerDef(const QString& key) const {
    for (const FieldDef& d : std::as_const(m_playerDefs))
        if (d.key == key)
            return &d;
    return nullptr;
}

const R25SaveEditorManager::FieldDef* R25SaveEditorManager::teamDef(const QString& key) const {
    for (const FieldDef& d : std::as_const(m_teamDefs))
        if (d.key == key)
            return &d;
    return nullptr;
}

namespace {
const R25SaveEditorManager::FieldDef& safe(const R25SaveEditorManager::FieldDef* d) {
    static const R25SaveEditorManager::FieldDef none = [] { R25SaveEditorManager::FieldDef f; f.kind = u"none"_s; return f; }();
    return d ? *d : none;
}
} // namespace

QVariant R25SaveEditorManager::fieldValue(qsizetype record, const FieldDef& d) const {
    if (d.kind == u"none"_s || record < 0)
        return {};
    const qsizetype at = record + d.rel;
    if (d.kind == u"text"_s)
        return readText(at, d.size);
    if (d.kind == u"bool"_s)
        return m_data.at(at) != 0;
    if (d.kind == u"float"_s)
        return double(std::round(readFloat(at) * 100.0f) / 100.0f);
    if (d.kind == u"colour"_s)
        return u"#%1%2%3"_s.arg(quint8(m_data.at(at)), 2, 16, QChar(u'0')).arg(quint8(m_data.at(at + 1)), 2, 16, QChar(u'0'))
            .arg(quint8(m_data.at(at + 2)), 2, 16, QChar(u'0'));
    return double(readInt(at, qMin(d.size, 8), builtinSigned(d.elemKind)));
}

// =================================================================================================================
// Players / teams
// =================================================================================================================

int R25SaveEditorManager::playerId(int index) const {
    const FieldDef* d = playerDef(u"id"_s);
    return d && playerAt(index) >= 0 ? int(readInt(playerAt(index) + d->rel, 4)) : 0;
}

int R25SaveEditorManager::clubId(int index) const {
    const FieldDef* d = teamDef(u"id"_s);
    return d && clubAt(index) >= 0 ? int(readInt(clubAt(index) + d->rel, 4)) : 0;
}

QString R25SaveEditorManager::playerName(int id) const {
    const int i = m_playerById.value(id, -1);
    if (i < 0)
        return id == 0 ? QString() : u"(player %1)"_s.arg(id);
    const qsizetype at = playerAt(i);
    return (fieldValue(at, safe(playerDef(u"firstname"_s))).toString() + u' ' + fieldValue(at, safe(playerDef(u"surname"_s))).toString()).trimmed();
}

QString R25SaveEditorManager::clubName(int id) const {
    const int i = m_clubById.value(id, -1);
    if (i < 0)
        return id == 0 ? QString() : u"(club %1)"_s.arg(id);
    return fieldValue(clubAt(i), safe(teamDef(u"fullName"_s))).toString();
}

QVariantMap R25SaveEditorManager::playerInfo(int id) const {
    QVariantMap m{{u"id"_s, id}, {u"playerIndex"_s, -1}, {u"known"_s, false}, {u"rating"_s, 0}, {u"role"_s, QString()},
                  {u"roles"_s, QVariantList()}, {u"age"_s, 0}, {u"club"_s, QString()}};
    const int p = m_playerById.value(id, -1);
    if (p < 0 && id > 0 && !m_career) {   // One of the game's players (an Academy club's roster can have them).
        loadDatabasePlayers();
        if (const auto it = m_dbPlayerIndex.constFind(id); it != m_dbPlayerIndex.constEnd())
            return dbPlayerInfo(m_dbPlayers.at(it.value()));
    }
    if (p < 0) {
        m[u"name"_s] = id == 0 ? u"(empty)"_s : u"(unknown player id %1)"_s.arg(id);
        m[u"first"_s] = QString();
        m[u"last"_s] = m[u"name"_s];
        return m;
    }
    const qsizetype at = playerAt(p);
    const auto num = [&](const char* key) { const FieldDef* d = playerDef(QString::fromLatin1(key)); return d ? fieldValue(at, *d).toInt() : 0; };
    m[u"first"_s] = fieldValue(at, safe(playerDef(u"firstname"_s)));
    m[u"last"_s] = fieldValue(at, safe(playerDef(u"surname"_s)));
    m[u"name"_s] = playerName(id);
    m[u"known"_s] = true;
    const int role = num("preferredRolePrimary");
    m[u"role"_s] = roleShort(role);
    m[u"roles"_s] = QVariantList{role, num("preferredRoleSecondary"), num("preferredRoleTertiary")};
    m[u"rating"_s] = playerRating(p);
    // Generate Best Lineup's goal kicker and play makers.
    m[u"placeKick"_s] = num("goalKicking");
    m[u"puntKick"_s] = num("kickingAccuracy");
    m[u"age"_s] = num("age");
    m[u"playerIndex"_s] = p;
    return m;
}

int R25SaveEditorManager::playerRating(int player) const {
    const qsizetype at = playerAt(player);
    if (at < 0)
        return 0;
    // The game's own OVR (rugby24.exe CPlayerRating::ratePlayerSkillsAndAttributes, see player_rating.h).
    const FieldDef* roleDef = playerDef(u"preferredRolePrimary"_s);
    const int role = roleDef ? fieldValue(at, *roleDef).toInt() : -1;
    return PlayerRating::rate(PlayerRating::Game::R25, role, [&](const char* name) {
        for (const auto cList = PlayerRating::keyCandidates(name); const QString& c : cList)
            if (const FieldDef* d = playerDef(c))
                return fieldValue(at, *d).toInt();
        return -1;
    });
}

int R25SaveEditorManager::teamRating(int team) const {
    // The game's NClubRating: the mean of the first lineup's players (shown rounded); the best 23 of the squad when
    // the club has no lineup.
    QList<int> ratings;
    const Ref l = lineupRef(team, 0);
    const Ref ids = l.ok() ? resolve(l, u"@c179eadf"_s) : Ref{};
    if (ids.ok()) {
        const int count = qMin(int(readInt(resolve(l, u"m_playersCount"_s).at, 2)), ids.count);
        for (int i = 0; i < count; ++i)
            if (const int p = m_playerById.value(int(readInt(ids.at + 4 * i, 4)), -1); p >= 0)
                ratings << playerRating(p);
    }
    if (ratings.isEmpty()) {
        const QList<int> squad = rosterIds(team);
        for (int id : std::as_const(squad))
            if (const int p = m_playerById.value(id, -1); p >= 0)
                ratings << playerRating(p);
        std::sort(ratings.begin(), ratings.end(), std::greater<int>());
        ratings = ratings.mid(0, 23);
    }
    return PlayerRating::team(ratings);
}

QVariantList R25SaveEditorManager::playerRows(const QString& filter) const {
    QVariantList out;
    const QString f = filter.trimmed();
    for (int i = 0; i < m_players.size(); ++i) {
        const qsizetype at = m_players.at(i);
        const QString first = fieldValue(at, safe(playerDef(u"firstname"_s))).toString();
        const QString last = fieldValue(at, safe(playerDef(u"surname"_s))).toString();
        const int id = playerId(i);
        if (!f.isEmpty() && !(first + u' ' + last).contains(f, Qt::CaseInsensitive) && QString::number(id) != f)
            continue;
        out << QVariantMap{{u"index"_s, i}, {u"id"_s, id}, {u"originalId"_s, fieldValue(at, safe(playerDef(u"academyId"_s)))},
                           {u"first"_s, first}, {u"last"_s, last}, {u"shirt"_s, fieldValue(at, safe(playerDef(u"shirtName"_s)))},
                           {u"age"_s, fieldValue(at, safe(playerDef(u"age"_s)))},
                           {u"female"_s, fieldValue(at, safe(playerDef(u"sex"_s))).toInt() == 1},
                           {u"role"_s, roleName(fieldValue(at, safe(playerDef(u"preferredRolePrimary"_s))).toInt())},
                           {u"rating"_s, playerRating(i)}};
    }
    return out;
}

QVariantList R25SaveEditorManager::teamRows(const QString& filter) const {
    QVariantList out;
    const QString f = filter.trimmed();
    for (int i = 0; i < m_clubs.size(); ++i) {
        const qsizetype at = m_clubs.at(i);
        const QString full = fieldValue(at, safe(teamDef(u"fullName"_s))).toString();
        const int id = clubId(i);
        if (!f.isEmpty() && !full.contains(f, Qt::CaseInsensitive) && QString::number(id) != f)
            continue;
        out << QVariantMap{{u"index"_s, i}, {u"id"_s, id}, {u"originalId"_s, fieldValue(at, safe(teamDef(u"academyId"_s)))},
                           {u"fullName"_s, full}, {u"shortName"_s, fieldValue(at, safe(teamDef(u"shortName"_s)))},
                           {u"abbreviation"_s, fieldValue(at, safe(teamDef(u"hudName"_s)))},
                           {u"primaryColour"_s, fieldValue(at, safe(teamDef(u"primaryRGBColour"_s)))},
                           {u"secondaryColour"_s, fieldValue(at, safe(teamDef(u"secondaryRGBColour"_s)))},
                           {u"female"_s, fieldValue(at, safe(teamDef(u"sex"_s))).toBool()},
                           {u"logo"_s, teamLogo(i)}, {u"logoUrl"_s, teamLogoUrl(i)}};
    }
    return out;
}

// The team logo names: games/Rugby 25/pc/save_editor/logos.txt in Blobset Tools' folder (the emblem value is the
// line's position, first line = 0; blank lines and "#" comments are skipped). Made with the game's ClubIcons list
// (clublist.lua) when it doesn't exist; read again when it changes.
QString R25SaveEditorManager::logosFile() const {
    return QDir(AppPaths::dataDir()).filePath(u"games/Rugby 25/pc/save_editor/logos.txt"_s);
}

QStringList R25SaveEditorManager::logoNames() const {
    const QString path = logosFile();
    QFileInfo info(path);
    if (!info.exists()) {
        QDir().mkpath(info.absolutePath());
        QFile out(path);
        if (out.open(QIODevice::WriteOnly | QIODevice::Text))
            out.write(R25Lists::clubIcons().join(u'\n').toLatin1() + '\n');
        info.refresh();
    }
    const QDateTime stamp = info.exists() ? info.lastModified() : QDateTime();
    if (m_logosLoaded && stamp == m_logosStamp)
        return m_logos;
    m_logosLoaded = true;
    m_logosStamp = stamp;
    m_logoUrls.clear();
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_logos = R25Lists::clubIcons();
        return m_logos;
    }
    m_logos.clear();
    for (const auto& rawList = in.readAll().split('\n'); const QByteArray& raw : rawList) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (!line.isEmpty() && !line.startsWith(u'#'))
            m_logos << line;
    }
    return m_logos;
}

QString R25SaveEditorManager::teamLogo(int team) const {
    const qsizetype at = clubAt(team);
    const FieldDef* d = teamDef(u"logoNumber"_s);
    if (at < 0 || !d)
        return {};
    if (const quint32 decal = decalOf(team); decal != 0) {
        const QString name = Rl26UserContent::decalName(m_path, decal);
        return name.isEmpty() ? u"Custom Logo"_s : name;
    }
    // An emblem number past the game's list (an Academy team's default, one past it): the game draws its custom
    // club emblem (icons.CustomClubIcon, "custom": "decalIdOrIcon.icon or icons.CustomClubIcon").
    const QStringList names = logoNames();
    const int index = fieldValue(at, *d).toInt();
    return index >= 0 && index < names.size() ? names.at(index) : u"custom"_s;
}

// The commentary name lists in the game's sound M3MP (sound\\dialogue.mempack.m3mp, 0x83AF3201ED1AE751), as the
// Save Editor reads them: dialogue_wildcardhash_<list>: u32 count, then per name u32 hash, u32 length, the name.
// Rugby 25 has the same file (same hash) with two lists: surnames and teams. Empty when the blobset loaded in Blobset
// Tools doesn't have it (the fields are then numbers).
const R25SaveEditorManager::Commentary& R25SaveEditorManager::commentary(const QString& list) const {
    Commentary& c = m_commentary[list];
    if (c.loaded)
        return c;
    c.loaded = true;
    const QString hash = u"83AF3201ED1AE751"_s;
    BlobsetEntry entry;
    if (!BlobsetEntryRegistry::findEntry(hash, entry))
        return c;
    M3mpToolManager sound;
    sound.loadM3mpFromBlobset(hash);
    const QString file = list == u"location"_s ? u"teamslocation"_s : list == u"mascot"_s ? u"teamsmascot"_s : list;
    const QByteArray data = sound.entryDataByPath(u"sound/dialogue_wildcardhash_"_s + file);
    qsizetype pos = 0;
    const auto u32 = [&data, &pos](quint32& value) {
        if (pos + 4 > data.size())
            return false;
        value = qFromLittleEndian<quint32>(data.constData() + pos);
        pos += 4;
        return true;
    };
    quint32 count = 0;
    if (!u32(count))
        return c;
    for (quint32 i = 0; i < count; ++i) {
        quint32 h = 0, length = 0;
        if (!u32(h) || !u32(length) || pos + length > data.size())
            break;
        c.hashes << h;
        QString name = QString::fromLatin1(data.mid(pos, length)).toLower();
        if (!name.isEmpty())
            name[0] = name[0].toUpper();
        c.names << name;
        pos += length;
    }
    return c;
}

quint32 R25SaveEditorManager::decalOf(int team) const {
    const qsizetype at = clubAt(team);
    const FieldDef* d = teamDef(u"decalId"_s);
    return at >= 0 && d ? static_cast<quint32>(readInt(at + d->rel, 4)) : 0;
}

QString R25SaveEditorManager::teamLogoUrl(int team) const {
    // A custom logo (Decals\\DecalData.SAV), drawn.
    if (const quint32 decal = decalOf(team); decal != 0)
        return Rl26UserContent::decalImageUrl(m_path, decal);
    const QString logo = teamLogo(team).toLower();
    if (logo.isEmpty())
        return {};
    if (const auto it = m_logoUrls.constFind(logo); it != m_logoUrls.constEnd())
        return it.value();
    const QString url = imageUrl(u"ui/club_logos/large_mirrored/%1"_s.arg(logo));
    m_logoUrls.insert(logo, url);
    return url;
}

QString R25SaveEditorManager::competitionLogoUrl(const QString& comp) const {
    const QString logo = u"comp:"_s + competitionLogoName(comp);
    if (const auto it = m_logoUrls.constFind(logo); it != m_logoUrls.constEnd())
        return it.value();
    const QString url = imageUrl(u"ui/logos_competition/large/%1"_s.arg(competitionLogoName(comp)));
    m_logoUrls.insert(logo, url);
    return url;
}

QStringList R25SaveEditorManager::listNames(const QString& list) const {
    if (list == u"countries"_s) return R25Lists::countries();
    if (list == u"affiliations"_s) return R25Lists::affiliations();
    if (list == u"stadiums"_s) return R25Lists::stadiums();
    if (list == u"roles"_s) return R25Lists::roles();
    if (list == u"conversionStyles"_s) return R25Lists::conversionStyles();
    if (list == u"clubTypes"_s) return R25Lists::teamTypes();
    if (list == u"movementProfiles"_s) return R25Lists::movementProfiles();
    if (list == u"temperaments"_s) return R25Lists::temperaments();
    if (list == u"photogrammetry"_s) return R25Lists::photogrammetry();
    if (list == u"sex"_s) return {u"Male"_s, u"Female"_s};
    if (list == u"status"_s) return kStatusReasons;
    return {};
}

QVariantList R25SaveEditorManager::choices(const QString& list, const QVariant& value) const {
    QVariantList out;
    const int v = value.toInt();
    if (list == u"@clubs"_s || list == u"@players"_s) {
        out << QVariantMap{{u"name"_s, u"None"_s}, {u"value"_s, 0}};
        if (list == u"@clubs"_s) {
            QList<QPair<QString, int>> clubs;
            for (int i = 0; i < m_clubs.size(); ++i)
                clubs << qMakePair(fieldValue(m_clubs.at(i), safe(teamDef(u"fullName"_s))).toString(), clubId(i));
            std::sort(clubs.begin(), clubs.end());
            for (const auto& [name, id] : std::as_const(clubs))
                out << QVariantMap{{u"name"_s, name}, {u"value"_s, id}};
        } else {
            for (int i = 0; i < m_players.size(); ++i)
                out << QVariantMap{{u"name"_s, playerName(playerId(i))}, {u"value"_s, playerId(i)}};
        }
        if (v != 0 && !(list == u"@clubs"_s ? m_clubById.contains(v) : m_playerById.contains(v)))
            out.insert(1, QVariantMap{{u"name"_s, u"(%1)"_s.arg(v)}, {u"value"_s, v}});
        return out;
    }
    // The commentary names (sound\\dialogue.mempack.m3mp): the field is a number when they aren't available.
    if (list.startsWith(u'#')) {
        const Commentary& c = commentary(list.mid(1));
        if (c.names.isEmpty())
            return out;
        const quint32 h = static_cast<quint32>(value.toDouble());
        if (!c.hashes.contains(h))
            out << QVariantMap{{u"name"_s, u"(0x%1)"_s.arg(h, 8, 16, QChar(u'0')).toUpper()}, {u"value"_s, double(h)}};
        for (int i = 0; i < c.names.size(); ++i)
            out << QVariantMap{{u"name"_s, c.names.at(i)}, {u"value"_s, double(c.hashes.at(i))}};
        return out;
    }
    if (list == u"@levels"_s || list == u"@decals"_s) {
        const bool levels = list == u"@levels"_s;
        const quint32 id = static_cast<quint32>(value.toDouble());
        const quint32 none = levels ? Rl26UserContent::kNoLevel : 0;
        const QList<Rl26UserContent::Item> items = levels ? Rl26UserContent::customStadiums(m_path)
                                                          : Rl26UserContent::decals(m_path);
        out << QVariantMap{{u"name"_s, u"None"_s}, {u"value"_s, double(none)}};
        bool found = id == none;
        QHash<QString, int> uses;
        for (const Rl26UserContent::Item& i : std::as_const(items))
            ++uses[i.name];
        for (const Rl26UserContent::Item& i : std::as_const(items)) {
            found = found || i.id == id;
            out << QVariantMap{{u"name"_s, uses.value(i.name) > 1 ? u"%1 (%2)"_s.arg(i.name).arg(i.id) : i.name}, {u"value"_s, double(i.id)}};
        }
        if (!found)
            out.insert(1, QVariantMap{{u"name"_s, levels ? u"Custom Stadium"_s : u"Custom Logo"_s}, {u"value"_s, double(id)}});
        return out;
    }
    // The career settings: {value, name} (the values the game saves).
    static const QHash<QString, QList<QPair<int, QString>>> kSettings = {
        {u"@halfLength"_s, {{5, u"5 Minutes"_s}, {7, u"7 Minutes"_s}, {10, u"10 Minutes"_s}, {15, u"15 Minutes"_s},
                            {20, u"20 Minutes"_s}, {40, u"40 Minutes"_s}}},
        {u"@difficulty"_s, {{0, u"Easiest"_s}, {1, u"Easy"_s}, {2, u"Medium"_s}, {3, u"Hard"_s}, {4, u"Hardest"_s}}},
        {u"@recruiting"_s, {{0, u"Always Get Your Player"_s}, {3, u"Realistic"_s}}},
        {u"@injuries"_s, {{0, u"None"_s}, {1, u"Reduced"_s}, {2, u"Realistic"_s}}}};
    if (const auto it = kSettings.constFind(list); it != kSettings.constEnd()) {
        bool found = false;
        for (const auto& [n, name] : it.value()) {
            found = found || n == v;
            out << QVariantMap{{u"name"_s, name}, {u"value"_s, n}};
        }
        if (!found)
            out.prepend(QVariantMap{{u"name"_s, u"(%1)"_s.arg(v)}, {u"value"_s, v}});
        return out;
    }
    const QStringList names = list == u"@logos"_s ? logoNames() : listNames(list);
    // Stadium ids start at 5 (R25Lists).
    const int base = list == u"stadiums"_s ? 5 : 0;
    if (v < base || v >= base + names.size())
        out << QVariantMap{{u"name"_s, list == u"@logos"_s && v == 0xFFFF ? u"Custom Logo"_s
                                      : list == u"@logos"_s           ? u"Custom (the game's default emblem, %1)"_s.arg(v)
                                                                      : u"(%1)"_s.arg(v)},
                           {u"value"_s, v}};
    for (int i = 0; i < names.size(); ++i)
        out << QVariantMap{{u"name"_s, names.at(i)}, {u"value"_s, base + i}};
    return out;
}

// =================================================================================================================
// Fields
// =================================================================================================================

QStringList R25SaveEditorManager::groups(const QString& kind) const {
    QStringList out;
    const QList<FieldDef>& defs = kind == u"team"_s ? m_teamDefs : m_playerDefs;
    for (const FieldDef& d : std::as_const(defs))
        if (!out.contains(d.group))
            out << d.group;
    return out;
}

QStringList R25SaveEditorManager::pageGroups(const QString& kind, const QString& page) const {
    if (kind == u"team"_s) {
        if (page == u"Details"_s)
            return {u"Names"_s, u"Details"_s, u"Colours"_s, u"Commentary"_s, u"Record"_s};
        if (page == u"Stadiums"_s)
            return {u"Stadiums"_s, u"Stadium 1"_s, u"Stadium 2"_s, u"Stadium 3"_s, u"Grand Final Ground"_s};
        return {};
    }
    if (kind == u"career"_s) {
        if (page == u"Settings"_s)
            return {u"Career"_s, u"Match Settings"_s, u"Money"_s};
        if (page == u"Selection"_s)
            return {u"Career Team"_s, u"Career Player"_s};
        return {};
    }
    if (kind == u"contract"_s)
        return {u"Contract"_s};
    if (page == u"Identity"_s)
        return {u"Name"_s, u"Details"_s, u"Career"_s, u"Status"_s, u"Roles"_s, u"Representative"_s, u"Record"_s};
    if (page == u"Ratings"_s)
        return {u"Attributes"_s, u"Contact"_s, u"Handling"_s, u"Kicking"_s};
    if (page == u"Stats"_s)
        return {u"Domestic Career Stats"_s, u"International Career Stats"_s};
    return {};
}

QVariantList R25SaveEditorManager::fields(const QString& kind, int index) const {
    if (kind == u"career"_s)
        return careerFields(index);
    QVariantList out;
    qsizetype record = -1;
    const QList<FieldDef>* defs = nullptr;
    if (kind == u"player"_s) {
        record = playerAt(index);
        defs = &m_playerDefs;
    } else if (kind == u"team"_s) {
        record = clubAt(index);
        defs = &m_teamDefs;
    } else if (kind == u"contract"_s) {
        const Ref rec = resolve(rootRef(), u"m_recruiting"_s);
        const Ref arr = child(rec, u"@c41b7a94"_s);
        const int count = int(readInt(child(rec, u"m_transfersPendingCount"_s).at, 2));
        if (!m_career || !arr.ok() || index < 0 || index >= count)
            return out;
        const qsizetype e = arr.at + qsizetype(index) * arr.size;
        const Ref r{e, arr.type, 0, 1, 0};
        const auto row = [&](const QString& key, const QString& label, const QString& path, const QString& list) {
            const Ref f = resolve(r, path);
            if (!f.ok())
                return;
            const int v = int(readInt(f.at, f.size));
            QVariantMap m{{u"key"_s, key}, {u"label"_s, label}, {u"group"_s, u"Contract"_s}, {u"readOnly"_s, false},
                          {u"slider"_s, false}, {u"min"_s, 0}, {u"offset"_s, u"0x"_s + QString::number(f.at - m_rootAt, 16).toUpper()},
                          {u"value"_s, v}};
            if (!list.isEmpty()) {
                m[u"kind"_s] = u"choice"_s;
                m[u"choices"_s] = choices(list, v);
            } else {
                m[u"kind"_s] = u"number"_s;
                m[u"max"_s] = f.size >= 4 ? 2147483647 : 65535;
            }
            out << m;
        };
        row(u"playerId"_s, u"Player"_s, u"playerId"_s, u"@players"_s);
        row(u"fromClubId"_s, u"From Club"_s, u"fromClubId"_s, u"@clubs"_s);
        row(u"toClubId"_s, u"To Club"_s, u"toClubId"_s, u"@clubs"_s);
        row(u"enactAtStartOfYear"_s, u"Moves At The Start Of"_s, u"enactAtStartOfYear"_s, {});
        row(u"expiresAtEndOfYear"_s, u"Contract Expires (end of)"_s, u"contract.expiresAtEndOfYear"_s, {});
        row(u"amountPerYear"_s, u"Contract (per year)"_s, u"contract.amountPerYear"_s, {});
        return out;
    }
    if (record < 0 || !defs)
        return out;
    for (const FieldDef& d : std::as_const(*defs)) {
        QVariantMap m{{u"key"_s, d.key}, {u"label"_s, d.label}, {u"group"_s, d.group}, {u"kind"_s, d.kind},
                      {u"value"_s, fieldValue(record, d)}, {u"min"_s, d.min}, {u"max"_s, d.max},
                      {u"offset"_s, u"+0x"_s + QString::number(d.rel, 16).toUpper()}, {u"readOnly"_s, d.readOnly},
                      {u"slider"_s, d.slider}};
        if (d.kind == u"float"_s)
            m[u"kind"_s] = u"number"_s;
        if (d.kind == u"choice"_s) {
            const QVariantList c = choices(d.list, m.value(u"value"_s));
            if (c.isEmpty())   // The commentary names aren't available: the hash as a number.
                m[u"kind"_s] = d.list.startsWith(u'#') ? u"big"_s : u"number"_s;
            else
                m[u"choices"_s] = c;
        }
        out << m;
    }
    if (kind == u"player"_s && m_career) {
        // The player's status (Player Status page).
        const int id = playerId(index);
        int reason = 0;
        for (const auto& vList = statusRows(); const QVariant& v : vList)
            if (v.toMap().value(u"id"_s).toInt() == id)
                reason = v.toMap().value(u"reason"_s).toInt();
        out << QVariantMap{{u"key"_s, u"@status"_s}, {u"label"_s, u"Status"_s}, {u"group"_s, u"Status"_s}, {u"kind"_s, u"choice"_s},
                           {u"value"_s, reason}, {u"choices"_s, choices(u"status"_s, reason)}, {u"readOnly"_s, true},
                           {u"offset"_s, QString()}};
    }
    return out;
}

bool R25SaveEditorManager::setField(const QString& kind, int index, const QString& key, const QVariant& value) {
    qsizetype record = -1;
    const FieldDef* def = nullptr;
    if (kind == u"player"_s) {
        record = playerAt(index);
        def = playerDef(key);
    } else if (kind == u"team"_s) {
        record = clubAt(index);
        def = teamDef(key);
    } else if (kind == u"career"_s) {
        if (!m_career)
            return false;
        record = m_rootAt;
        for (const FieldDef& d : std::as_const(m_careerDefs))
            if (d.key == key)
                def = &d;
    } else if (kind == u"contract"_s) {
        const Ref rec = resolve(rootRef(), u"m_recruiting"_s);
        const Ref arr = child(rec, u"@c41b7a94"_s);
        if (!m_career || !arr.ok() || index < 0)
            return false;
        const QHash<QString, QString> paths = {{u"playerId"_s, u"playerId"_s}, {u"fromClubId"_s, u"fromClubId"_s},
                                               {u"toClubId"_s, u"toClubId"_s}, {u"enactAtStartOfYear"_s, u"enactAtStartOfYear"_s},
                                               {u"expiresAtEndOfYear"_s, u"contract.expiresAtEndOfYear"_s},
                                               {u"amountPerYear"_s, u"contract.amountPerYear"_s}};
        const Ref f = resolve({arr.at + qsizetype(index) * arr.size, arr.type, 0, 1, 0}, paths.value(key));
        if (!f.ok())
            return false;
        writeInt(f.at, f.size, value.toLongLong());
        edited();
        return true;
    }
    if (record < 0 || !def || def->readOnly)
        return false;
    const qsizetype at = record + def->rel;
    if (def->kind == u"text"_s) {
        writeText(at, def->size, value.toString());
    } else if (def->kind == u"bool"_s) {
        m_data[at] = value.toBool() ? 1 : 0;
    } else if (def->kind == u"float"_s) {
        const float f = float(value.toDouble());
        quint32 bits;
        std::memcpy(&bits, &f, 4);
        writeInt(at, 4, bits);
    } else if (def->kind == u"colour"_s) {
        QString s = value.toString();
        if (s.startsWith(u'#'))
            s = s.mid(1);
        const uint rgb = QStringView(s).left(6).toUInt(nullptr, 16);
        m_data[at] = char((rgb >> 16) & 0xFF);
        m_data[at + 1] = char((rgb >> 8) & 0xFF);
        m_data[at + 2] = char(rgb & 0xFF);
    } else {
        qint64 v = value.toLongLong();
        if (def->max > def->min)
            v = qBound<qint64>(qint64(def->min), v, qint64(def->max));
        writeInt(at, qMin(def->size, 8), v);
    }
    // The game reads the match difficulty from matchDifficultyIndex (above Hardest: a custom gameplay modifier), so
    // the two are kept together as the game sets them.
    if (kind == u"career"_s && key == u"settings.matchDifficulty"_s) {
        const Ref difficultyIndex = resolve(rootRef(), u"baseSchema.m_settings.matchDifficultyIndex"_s);
        if (difficultyIndex.ok())
            writeInt(difficultyIndex.at, 1, value.toLongLong());
    }
    // The emblem is a custom logo or an icon: m_iconCategory / m_iconIndex 255 / 65535 with a custom logo (as the
    // game saves them), and picking an icon drops the custom logo.
    if (kind == u"team"_s && (key == u"decalId"_s || key == u"logoNumber"_s)) {
        const Ref icon = resolve({record, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_identity.m_decalIdOrIcon"_s);
        const Member* category = icon.ok() ? member(icon.type, u"m_iconCategory"_s) : nullptr;
        const Member* index = icon.ok() ? member(icon.type, u"m_iconIndex"_s) : nullptr;
        const Member* decal = icon.ok() ? member(icon.type, u"m_decalId"_s) : nullptr;
        if (category && index && decal) {
            if (key == u"decalId"_s) {
                const bool custom = value.toLongLong() != 0;
                writeInt(icon.at + category->off, 1, custom ? 0xFF : 0);
                if (custom)
                    writeInt(icon.at + index->off, 2, 0xFFFF);
                else if (readInt(icon.at + index->off, 2) == 0xFFFF)
                    writeInt(icon.at + index->off, 2, 0);
            } else {
                writeInt(icon.at + decal->off, 4, 0);
                writeInt(icon.at + category->off, 1, 0);
            }
        }
    }
    edited();
    return true;
}

QVariantList R25SaveEditorManager::careerFields(int page) const {
    QVariantList out;
    for (const FieldDef& d : std::as_const(m_careerDefs)) {
        const bool selection = d.path.startsWith(u"#1|"_s);
        if ((page == 1) != selection)
            continue;
        QVariantMap m{{u"key"_s, d.key}, {u"label"_s, d.label}, {u"group"_s, d.group}, {u"kind"_s, d.kind == u"float"_s ? u"number"_s : d.kind},
                      {u"value"_s, fieldValue(m_rootAt, d)}, {u"min"_s, d.min}, {u"max"_s, d.max},
                      {u"offset"_s, u"0x"_s + QString::number(d.rel, 16).toUpper()}, {u"readOnly"_s, d.readOnly}, {u"slider"_s, false}};
        if (d.kind == u"choice"_s)
            m[u"choices"_s] = choices(d.list, m.value(u"value"_s));
        out << m;
    }
    return out;
}

// paTeamVisualConfig / paCharacterVisualConfig objects as fields: named members, colours from their _r/_g/_b bytes.
QVariantList R25SaveEditorManager::objectFields(qsizetype at, int type, const QString& prefix, const QString& group) const {
    QVariantList out;
    if (type < 0)
        return out;
    QList<Member> members = m_types.at(type).members;
    std::sort(members.begin(), members.end(), [](const Member& a, const Member& b) { return a.name < b.name; });
    QSet<QString> colours;
    for (const Member& m : std::as_const(members)) {
        if (m.name.isEmpty() || m.type >= 0)
            continue;
        if (m.name.endsWith(u"_r"_s) || m.name.endsWith(u"_g"_s) || m.name.endsWith(u"_b"_s)) {
            const QString base = m.name.left(m.name.size() - 2);
            if (colours.contains(base))
                continue;
            const Member* r = member(type, base + u"_r"_s);
            const Member* g = member(type, base + u"_g"_s);
            const Member* b = member(type, base + u"_b"_s);
            if (r && g && b) {
                colours.insert(base);
                out << QVariantMap{{u"key"_s, prefix + base}, {u"name"_s, base}, {u"label"_s, pretty(base)}, {u"group"_s, group},
                                   {u"kind"_s, u"colour"_s}, {u"readOnly"_s, false}, {u"offset"_s, QString()},
                                   {u"value"_s, u"#%1%2%3"_s.arg(quint8(m_data.at(at + r->off)), 2, 16, QChar(u'0'))
                                                    .arg(quint8(m_data.at(at + g->off)), 2, 16, QChar(u'0'))
                                                    .arg(quint8(m_data.at(at + b->off)), 2, 16, QChar(u'0'))}};
                continue;
            }
        }
        const int size = m.size * m.count;
        if (size > 8)
            continue;
        const qint64 v = readInt(at + m.off, size, builtinSigned(m.kind));
        out << QVariantMap{{u"key"_s, prefix + m.name}, {u"name"_s, m.name}, {u"label"_s, pretty(m.name)}, {u"group"_s, group},
                           {u"kind"_s, m.kind == 0xFDE8 ? u"bool"_s : u"number"_s},
                           {u"value"_s, m.kind == 0xFDE8 ? QVariant(v != 0) : QVariant(double(v))}, {u"min"_s, 0},
                           {u"max"_s, size >= 4 ? 2147483647 : int((qint64(1) << (8 * size)) - 1)},
                           {u"readOnly"_s, false}, {u"slider"_s, false}, {u"offset"_s, u"+0x"_s + QString::number(m.off, 16).toUpper()}};
    }
    return out;
}

bool R25SaveEditorManager::setObjectField(qsizetype at, int type, const QString& key, const QVariant& value) {
    if (type < 0)
        return false;
    const Member* r = member(type, key + u"_r"_s);
    if (r && value.toString().startsWith(u'#')) {
        const Member* g = member(type, key + u"_g"_s);
        const Member* b = member(type, key + u"_b"_s);
        if (!g || !b)
            return false;
        const uint rgb = QStringView(value.toString()).mid(1, 6).toUInt(nullptr, 16);
        m_data[at + r->off] = char((rgb >> 16) & 0xFF);
        m_data[at + g->off] = char((rgb >> 8) & 0xFF);
        m_data[at + b->off] = char(rgb & 0xFF);
        edited();
        return true;
    }
    const Member* m = member(type, key);
    if (!m || m->type >= 0 || m->size * m->count > 8)
        return false;
    writeInt(at + m->off, m->size * m->count, m->kind == 0xFDE8 ? (value.toBool() ? 1 : 0) : value.toLongLong());
    edited();
    return true;
}

QVariantList R25SaveEditorManager::appearanceFields(int player) const {
    const qsizetype at = playerAt(player);
    if (at < 0)
        return {};
    // paPlayer's visual config: the type of the unnamed member after its count (0x860d1a1b).
    const Ref v = resolve({at, m_playerArray.type, 0, 1, 0}, playerPrefix() + u"@860d1a1b"_s);
    return v.ok() ? objectFields(v.at, v.type, QString(), u"Appearance"_s) : QVariantList();
}

bool R25SaveEditorManager::setAppearanceField(int player, const QString& key, const QVariant& value) {
    const qsizetype at = playerAt(player);
    const Ref v = at >= 0 ? resolve({at, m_playerArray.type, 0, 1, 0}, playerPrefix() + u"@860d1a1b"_s) : Ref();
    return v.ok() && setObjectField(v.at, v.type, key, value);
}

// =================================================================================================================
// Roster / lineups / jerseys
// =================================================================================================================

QList<int> R25SaveEditorManager::rosterIds(int team) const {
    QList<int> out;
    const qsizetype at = clubAt(team);
    if (at < 0)
        return out;
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    const Ref count = resolve(club, clubPrefix() + u"m_rosterCount"_s);
    const Ref ids = resolve(club, clubPrefix() + u"@d72f45a8"_s);
    if (!count.ok() || !ids.ok())
        return out;
    const int n = qMin(int(readInt(count.at, 2)), ids.count);
    for (int i = 0; i < n; ++i)
        out << int(readInt(ids.at + 4 * i, 4));
    return out;
}

QVariantList R25SaveEditorManager::rosterRows(int team) const {
    QVariantList out;
    const QList<int> ids = rosterIds(team);
    for (int i = 0; i < ids.size(); ++i) {
        QVariantMap m = playerInfo(ids.at(i));
        m[u"slot"_s] = i;
        out << m;
    }
    return out;
}

namespace {
void writeRoster(QByteArray& data, qsizetype countAt, qsizetype idsAt, int max, const QList<int>& ids) {
    for (int i = 0; i < max; ++i) {
        const quint32 v = i < ids.size() ? quint32(ids.at(i)) : 0;
        qToLittleEndian(v, reinterpret_cast<uchar*>(data.data()) + idsAt + 4 * i);
    }
    qToLittleEndian(quint16(ids.size()), reinterpret_cast<uchar*>(data.data()) + countAt);
}
} // namespace

bool R25SaveEditorManager::addRosterPlayer(int team, int playerId) {
    const qsizetype at = clubAt(team);
    QList<int> ids = rosterIds(team);
    if (at < 0 || playerId <= 0)
        return false;
    if (ids.size() >= rosterMax()) {
        setStatus(false, u"The roster is full (%1 players)."_s.arg(rosterMax()));
        return false;
    }
    if (ids.contains(playerId)) {
        setStatus(false, u"That player is already in the roster."_s);
        return false;
    }
    ids << playerId;
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    writeRoster(m_data, resolve(club, clubPrefix() + u"m_rosterCount"_s).at, resolve(club, clubPrefix() + u"@d72f45a8"_s).at, rosterMax(), ids);
    edited();
    return true;
}

bool R25SaveEditorManager::removeRosterPlayer(int team, int slot) {
    const qsizetype at = clubAt(team);
    QList<int> ids = rosterIds(team);
    if (at < 0 || slot < 0 || slot >= ids.size())
        return false;
    ids.removeAt(slot);
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    writeRoster(m_data, resolve(club, clubPrefix() + u"m_rosterCount"_s).at, resolve(club, clubPrefix() + u"@d72f45a8"_s).at, rosterMax(), ids);
    edited();
    return true;
}

bool R25SaveEditorManager::moveRosterPlayer(int team, int slot, int delta) {
    const qsizetype at = clubAt(team);
    QList<int> ids = rosterIds(team);
    const int to = slot + delta;
    if (at < 0 || slot < 0 || slot >= ids.size() || to < 0 || to >= ids.size())
        return false;
    ids.move(slot, to);
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    writeRoster(m_data, resolve(club, clubPrefix() + u"m_rosterCount"_s).at, resolve(club, clubPrefix() + u"@d72f45a8"_s).at, rosterMax(), ids);
    edited();
    return true;
}

bool R25SaveEditorManager::sortRoster(int team) {
    const qsizetype at = clubAt(team);
    QList<int> ids = rosterIds(team);
    if (at < 0 || ids.isEmpty())
        return false;
    std::stable_sort(ids.begin(), ids.end(), [this](int a, int b) {
        const QVariantMap pa = playerInfo(a), pb = playerInfo(b);
        return pa.value(u"last"_s).toString().compare(pb.value(u"last"_s).toString(), Qt::CaseInsensitive) < 0;
    });
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    writeRoster(m_data, resolve(club, clubPrefix() + u"m_rosterCount"_s).at, resolve(club, clubPrefix() + u"@d72f45a8"_s).at, rosterMax(), ids);
    edited();
    return true;
}

QVariantList R25SaveEditorManager::pickablePlayers(const QString& filter) const {
    QVariantList out;
    const QString f = filter.trimmed();
    // Who's in which club's roster.
    QHash<int, QString> clubOf;
    for (int c = 0; c < m_clubs.size(); ++c) {
        const QString name = fieldValue(m_clubs.at(c), safe(teamDef(u"fullName"_s))).toString();
        for (const auto& idList = rosterIds(c); int id : idList)
            clubOf.insert(id, name);
    }
    for (int i = 0; i < m_players.size(); ++i) {
        const int id = playerId(i);
        const QString name = playerName(id);
        if (!f.isEmpty() && !name.contains(f, Qt::CaseInsensitive) && QString::number(id) != f)
            continue;
        QVariantMap m = playerInfo(id);
        m[u"club"_s] = clubOf.value(id, u"No club"_s);
        m[u"custom"_s] = true;
        out << m;
    }
    // Academy saves: the game's own players too (their database club), after the save's.
    if (!m_career) {
        loadDatabasePlayers();
        for (const DbPlayer& p : std::as_const(m_dbPlayers)) {
            const QString name = (p.first + u' ' + p.last).trimmed();
            if (!f.isEmpty() && !name.contains(f, Qt::CaseInsensitive) && !p.club.contains(f, Qt::CaseInsensitive)
                && QString::number(p.id) != f)
                continue;
            out << dbPlayerInfo(p);
            if (out.size() >= 600)
                break;
        }
    }
    return out;
}

bool R25SaveEditorManager::databasePlayersAvailable() const {
    if (m_career)
        return true;
    loadDatabasePlayers();
    return !m_dbPlayers.isEmpty();
}

// The game's database players (defaultdata_players in the loaded blobset's database M3MP), when it's Rugby 25's.
void R25SaveEditorManager::loadDatabasePlayers() const {
    if (m_dbLoaded)
        return;
    const QString hash = u"2BE30C8187CABAF6"_s;
    BlobsetEntry entry;
    if (!BlobsetEntryRegistry::findEntry(hash, entry))
        return;   // (Tried again later: the blobset may be loaded after the save.)
    m_dbLoaded = true;
    M3mpToolManager m3mp;
    m3mp.loadM3mpFromBlobset(hash);
    BigAntDb::Table players;
    BigAntDb::Table clubs;
    if (!players.read(m3mp.entryDataByPath(u"defaultdata/defaultdata_players"_s)).isEmpty()
        || !players.schema().newTypeNumbers)   // (Rugby League 26's database: not this game's players.)
        return;
    // Each player's club: the clubs' rosters.
    QHash<int, QString> clubOf;
    if (clubs.read(m3mp.entryDataByPath(u"defaultdata/defaultdata_clubs"_s)).isEmpty()) {
        const BigAntDb::Schema& s = clubs.schema();
        QStringList keys;
        if (const int l = s.list(u"roster"_s); l >= 0)
            for (int f : std::as_const(s.lists[l].fields))
                if (s.fields[f].type != BigAntDb::ValueType::Derived)
                    keys << s.fields[f].key;
        for (int r = 0; r < clubs.count(); ++r) {
            if (!clubs.listPresent(r, u"roster"_s))
                continue;
            const QString name = clubs.str(r, u"fullName"_s);
            for (const QString& k : std::as_const(keys))
                if (const int id = clubs.num(r, k); id > 0 && !clubOf.contains(id))
                    clubOf.insert(id, name);
        }
    }
    m_dbPlayers.reserve(players.count());
    for (int r = 0; r < players.count(); ++r) {
        DbPlayer p;
        p.id = players.num(r, u"id"_s, -1);
        if (p.id <= 0 || m_playerById.contains(p.id))
            continue;
        p.first = players.str(r, u"firstname"_s);
        p.last = players.str(r, u"surname"_s);
        p.roles[0] = players.num(r, u"preferredRolePrimary"_s, -1);
        p.roles[1] = players.num(r, u"preferredRoleSecondary"_s, -1);
        p.roles[2] = players.num(r, u"preferredRoleTertiary"_s, -1);
        p.age = players.num(r, u"age"_s);
        p.club = clubOf.value(p.id, u"No club"_s);
        p.rating = PlayerRating::rate(PlayerRating::Game::R25, p.roles[0], [&](const char* name) {
            for (const auto cList = PlayerRating::keyCandidates(name); const QString& c : cList)
                if (players.schema().has(c))
                    return players.num(r, c);
            return -1;
        });
        m_dbPlayerIndex.insert(p.id, int(m_dbPlayers.size()));
        m_dbPlayers << p;
    }
}

// playerInfo()'s map for one of the game's players (not in the save: no record to open).
QVariantMap R25SaveEditorManager::dbPlayerInfo(const DbPlayer& p) const {
    return QVariantMap{{u"id"_s, p.id}, {u"playerIndex"_s, -1}, {u"known"_s, true}, {u"rating"_s, p.rating},
                       {u"role"_s, roleShort(p.roles[0])}, {u"roles"_s, QVariantList{p.roles[0], p.roles[1], p.roles[2]}},
                       {u"age"_s, p.age}, {u"club"_s, p.club}, {u"first"_s, p.first}, {u"last"_s, p.last},
                       {u"name"_s, (p.first + u' ' + p.last).trimmed()}, {u"custom"_s, false}, {u"database"_s, true}};
}

R25SaveEditorManager::Ref R25SaveEditorManager::lineupRef(int team, int list) const {
    const qsizetype at = clubAt(team);
    if (at < 0 || list < 0)
        return {};
    return resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"@480bed19#%1"_s.arg(list));
}

QVariantList R25SaveEditorManager::matchLists(int team) const {
    QVariantList out;
    const qsizetype at = clubAt(team < 0 ? 0 : team);
    if (at < 0)
        return out;
    const Ref count = resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_lineupsCount"_s);
    const int n = qMin(8, int(readInt(count.at, 2)));
    // Only the union lineups: Rugby 25 doesn't play the league (Standard) and Nines ones (they stay in the save as
    // they are). The list key keeps the lineup's own index.
    for (int i = 0; i < n; ++i) {
        const int category = lineupCategory(team < 0 ? 0 : team, i);
        if (category != 1)
            continue;
        const Ref l = lineupRef(team < 0 ? 0 : team, i);
        const QString name = readText(resolve(l, u"m_name"_s).at, 16);
        out << QVariantMap{{u"list"_s, u"L%1"_s.arg(i)},
                           {u"title"_s, u"%1. %2 (%3)"_s.arg(out.size() + 1).arg(name.isEmpty() ? u"Lineup"_s : name,
                                                                                 kLineupCategories.value(category))},
                           {u"shirts"_s, false}};
    }
    return out;
}

bool R25SaveEditorManager::listPresent(int team, const QString& list) const {
    const int i = QStringView(list).mid(1).toInt();
    const qsizetype at = clubAt(team);
    if (at < 0)
        return false;
    return i < int(readInt(resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_lineupsCount"_s).at, 2));
}

int R25SaveEditorManager::lineupCount(int team) const {
    const qsizetype at = clubAt(team);
    return at < 0 ? 0 : qMin(8, int(readInt(resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_lineupsCount"_s).at, 2)));
}

bool R25SaveEditorManager::setListPresent(int team, const QString& list, bool on) {
    const int i = QStringView(list).mid(1).toInt();
    const int count = lineupCount(team);
    if (on || i < 0 || i >= count)
        return on && i < count;
    if (count <= 1) {
        setStatus(false, u"A club keeps at least one lineup."_s);
        return false;
    }
    // Remove it: the later lineups move up, the last slot is cleared.
    const Ref first = lineupRef(team, 0);
    const qsizetype at = first.at + qsizetype(i) * first.size;
    const qsizetype end = first.at + qsizetype(count) * first.size;
    std::memmove(m_data.data() + at, m_data.constData() + at + first.size, size_t(end - at - first.size));
    std::memset(m_data.data() + end - first.size, 0, size_t(first.size));
    writeInt(resolve({clubAt(team), m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_lineupsCount"_s).at, 2, count - 1);
    edited();
    return true;
}

QString R25SaveEditorManager::lineupName(int team, const QString& list) const {
    const Ref l = lineupRef(team, QStringView(list).mid(1).toInt());
    const Ref name = resolve(l, u"m_name"_s);
    return name.ok() ? readText(name.at, name.size * name.count) : QString();
}

bool R25SaveEditorManager::setLineupName(int team, const QString& list, const QString& name) {
    const int i = QStringView(list).mid(1).toInt();
    if (i < 0 || i >= lineupCount(team) || name == lineupName(team, list))
        return false;
    const Ref n = resolve(lineupRef(team, i), u"m_name"_s);
    if (!n.ok())
        return false;
    writeText(n.at, n.size * n.count, name);
    edited();
    return true;
}

int R25SaveEditorManager::addLineup(int team) {
    const int count = lineupCount(team);
    if (count <= 0 || count >= 8) {
        setStatus(false, count >= 8 ? u"A club has at most 8 lineups."_s : u"The club has no lineup to copy."_s);
        return -1;
    }
    // (A copy of the first union lineup, the only kind Rugby 25 plays.)
    int source = 0;
    for (int i = 0; i < count; ++i)
        if (lineupCategory(team, i) == 1) {
            source = i;
            break;
        }
    const Ref first = lineupRef(team, source);
    const Ref slot0 = lineupRef(team, 0);
    std::memmove(m_data.data() + slot0.at + qsizetype(count) * slot0.size, m_data.constData() + first.at, size_t(first.size));
    writeInt(resolve({clubAt(team), m_clubArray.type, 0, 1, 0}, clubPrefix() + u"m_lineupsCount"_s).at, 2, count + 1);
    const Ref n = resolve(lineupRef(team, count), u"m_name"_s);
    if (n.ok())
        writeText(n.at, n.size * n.count, u"Lineup %1"_s.arg(count + 1));
    edited();
    return count;
}

int R25SaveEditorManager::lineupCategory(int team, int list) const {
    const Ref l = lineupRef(team, list);
    const Ref c = l.ok() ? resolve(l, u"m_category"_s) : Ref();
    return c.ok() ? int(readInt(c.at, 1)) : 0;
}

QVariantList R25SaveEditorManager::lineupRows(int team, const QString& list) const {
    QVariantList rows;
    const int index = QStringView(list).mid(1).toInt();
    const Ref l = lineupRef(team, index);
    if (!l.ok())
        return rows;
    const Ref players = resolve(l, u"@c179eadf"_s);
    const int count = int(readInt(resolve(l, u"m_playersCount"_s).at, 2));
    // The lineup's players (league 17, union 23, nines 14): the starters by position, then the bench.
    const QStringList& names = slotNames(lineupCategory(team, index));
    for (int i = 0; i < qMin(qMax(count, 1), players.count); ++i) {
        const int id = int(readInt(players.at + 4 * i, 4));
        QVariantMap row = playerInfo(id);
        QStringList roles;
        for (const auto& rList = row.value(u"roles"_s).toList(); const QVariant& r : rList)
            roles << roleShort(r.toInt());
        row[u"roles"_s] = roles.join(u" / "_s);
        row[u"present"_s] = true;
        row[u"key"_s] = u"p:%1"_s.arg(i);
        row[u"position"_s] = u"%1 - %2"_s.arg(i + 1).arg(i < names.size() ? names.at(i) : u"Replacement %1"_s.arg(i - names.size() + 1));
        rows << row;
    }
    return rows;
}

QVariantList R25SaveEditorManager::teamRoles(int team, const QString& list) const {
    QVariantList rows;
    const Ref l = lineupRef(team, QStringView(list).mid(1).toInt());
    if (!l.ok())
        return rows;
    const Ref roles = resolve(l, u"@1da459df"_s);
    for (int r = 0; r < roles.count; ++r) {
        QVariantMap row = playerInfo(int(readInt(roles.at + 4 * r, 4)));
        QStringList rs;
        for (const auto& xList = row.value(u"roles"_s).toList(); const QVariant& x : xList)
            rs << roleShort(x.toInt());
        row[u"roles"_s] = rs.join(u" / "_s);
        row[u"present"_s] = true;
        row[u"key"_s] = u"r:%1"_s.arg(r);
        row[u"name"_s] = kLineupRoles.value(r, u"Role %1"_s.arg(r + 1));
        rows << row;
    }
    return rows;
}

bool R25SaveEditorManager::setLineupSlot(int team, const QString& list, const QString& key, int playerId) {
    const Ref l = lineupRef(team, QStringView(list).mid(1).toInt());
    const QStringList parts = key.split(u':');
    if (!l.ok() || parts.size() != 2)
        return false;
    const int slot = parts.at(1).toInt();
    if (parts.at(0) == u"r"_s) {
        const Ref roles = resolve(l, u"@1da459df"_s);
        if (slot < 0 || slot >= roles.count)
            return false;
        writeInt(roles.at + 4 * slot, 4, playerId);
    } else {
        const Ref players = resolve(l, u"@c179eadf"_s);
        if (slot < 0 || slot >= players.count)
            return false;
        writeInt(players.at + 4 * slot, 4, playerId);
        const Ref count = resolve(l, u"m_playersCount"_s);
        if (readInt(count.at, 2) <= slot)
            writeInt(count.at, 2, slot + 1);
    }
    edited();
    return true;
}

QVariantList R25SaveEditorManager::pickerRows(const QString& filter, int team, bool squadOnly) const {
    QVariantList out;
    const auto toRow = [](const QVariantMap& m) {
        return QVariantMap{{u"id"_s, m.value(u"id"_s)}, {u"first"_s, m.value(u"first"_s)}, {u"last"_s, m.value(u"last"_s)},
                           {u"clubName"_s, m.value(u"club"_s)}, {u"roleName"_s, m.value(u"role"_s)},
                           {u"age"_s, m.value(u"age"_s)}, {u"rating"_s, m.value(u"rating"_s)}};
    };
    if (squadOnly) {
        const QString f = filter.trimmed();
        for (const auto& idList = rosterIds(team); int id : idList) {
            const QVariantMap m = playerInfo(id);
            if (f.isEmpty() || m.value(u"name"_s).toString().contains(f, Qt::CaseInsensitive) || QString::number(id) == f)
                out << toRow(m);
        }
        return out;
    }
    for (const auto& vList = pickablePlayers(filter); const QVariant& v : vList)
        out << toRow(v.toMap());
    return out;
}

// The C# editors' Generate Best Lineup, for each of the club's lineups: each slot gets the best rated player whose
// primary role fits it (slotRoles: a union fly half fits a league five-eighth, ...), then the secondary / tertiary
// role, then anyone left; captain the best rated, goal kicker the best goal kicking, play makers the best kicking
// accuracy.
QString R25SaveEditorManager::generateBestLineup(int team) {
    if (clubAt(team) < 0)
        return u"No team."_s;
    struct P {
        int id, rating, roles[3], place, punt;
    };
    QList<P> players;
    for (const auto& idList = rosterIds(team); int id : idList) {
        const QVariantMap m = playerInfo(id);
        if (!m.value(u"known"_s).toBool())
            continue;
        const QVariantList roles = m.value(u"roles"_s).toList();
        players << P{id, m.value(u"rating"_s).toInt(), {roles.value(0, -1).toInt(), roles.value(1, -1).toInt(), roles.value(2, -1).toInt()},
                     m.value(u"placeKick"_s).toInt(), m.value(u"puntKick"_s).toInt()};
    }
    if (players.isEmpty())
        return u"The roster is empty."_s;
    std::stable_sort(players.begin(), players.end(), [](const P& a, const P& b) { return a.rating > b.rating; });
    QStringList missing;
    for (int list = 0; list < lineupCount(team); ++list) {
        const Ref l = lineupRef(team, list);
        const Ref ids = resolve(l, u"@c179eadf"_s);
        const Ref roles = resolve(l, u"@1da459df"_s);
        const int count = qMin(int(readInt(resolve(l, u"m_playersCount"_s).at, 2)), ids.count);
        if (count <= 0)
            continue;
        const QList<QList<int>>& order = slotRoles(lineupCategory(team, list));
        QList<int> used;
        for (int slot = 0; slot < count; ++slot) {
            const QList<int> fits = order.value(slot);
            int pick = 0;
            for (int which = 0; which < 3 && pick == 0; ++which)
                for (int role : fits) {
                    for (const P& p : std::as_const(players))
                        if (p.roles[which] == role && !used.contains(p.id)) {
                            pick = p.id;
                            break;
                        }
                    if (pick != 0)
                        break;
                }
            if (pick == 0)   // Anyone left, the best rated.
                for (const P& p : std::as_const(players))
                    if (!used.contains(p.id)) {
                        pick = p.id;
                        break;
                    }
            if (pick == 0) {
                missing << u"%1 slot %2"_s.arg(kLineupCategories.value(lineupCategory(team, list))).arg(slot + 1);
                continue;
            }
            used << pick;
            writeInt(ids.at + 4 * slot, 4, pick);
        }
        QList<P> in;
        for (const P& p : std::as_const(players))
            if (used.contains(p.id))
                in << p;
        if (in.isEmpty() || !roles.ok() || roles.count < 4)
            continue;
        QList<P> place = in, punt = in;
        std::stable_sort(place.begin(), place.end(), [](const P& a, const P& b) { return a.place > b.place; });
        std::stable_sort(punt.begin(), punt.end(), [](const P& a, const P& b) { return a.punt > b.punt; });
        writeInt(roles.at, 4, in.at(0).id);
        writeInt(roles.at + 4, 4, place.at(0).id);
        writeInt(roles.at + 8, 4, punt.at(0).id);
        writeInt(roles.at + 12, 4, punt.value(1, punt.at(0)).id);
    }
    edited();
    missing.removeDuplicates();
    return missing.isEmpty() ? QString() : u"Not enough players in the roster for: "_s + missing.join(u", "_s) + u'.';
}

QVariantMap R25SaveEditorManager::jerseys(int team) const {
    QVariantMap out{{u"ok"_s, false}};
    const qsizetype at = clubAt(team);
    if (at < 0)
        return out;
    const Ref club{at, m_clubArray.type, 0, 1, 0};
    const Ref uniformArray = resolve(club, clubPrefix() + u"@cb5d8166"_s);
    const int count = qMin(uniformArray.ok() ? uniformArray.count : 0, int(readInt(resolve(club, clubPrefix() + u"m_uniformsCount"_s).at, 2)));
    QVariantList uniforms;
    for (int u = 0; u < count; ++u) {
        const Ref j = resolve(club, clubPrefix() + u"@cb5d8166#%1"_s.arg(u));
        const QString name = readText(resolve(j, u"name"_s).at, 25);
        const bool nines = readInt(resolve(j, u"m_isNines"_s).at, 1) != 0;
        uniforms << QVariantMap{{u"index"_s, u}, {u"name"_s, nines ? name + u" (Nines)"_s : name}, {u"hidden"_s, false}};
    }
    out.insert(u"ok"_s, true);
    out.insert(u"count"_s, count);
    out.insert(u"max"_s, uniformArray.ok() ? uniformArray.count : 0);
    out.insert(u"uniforms"_s, uniforms);
    out.insert(u"slots"_s, QVariantList());
    return out;
}

QVariantList R25SaveEditorManager::jerseyFields(int team, int uniform) const {
    const qsizetype at = clubAt(team);
    if (at < 0)
        return {};
    const Ref j = resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"@cb5d8166#%1"_s.arg(uniform));
    const Ref config = resolve(j, u"m_config"_s);
    if (!config.ok())
        return {};
    QVariantList out = objectFields(config.at, config.type, u"j:%1:"_s.arg(uniform), u"Jersey"_s);
    // Group them like the Database Editor (decals, pants, socks, ...).
    for (QVariant& v : out) {
        QVariantMap m = v.toMap();
        const QString key = m.value(u"key"_s).toString().section(u':', 2);
        m[u"group"_s] = key.startsWith(u"pantsDecal"_s) ? u"Pants Decals"_s
                      : key.startsWith(u"decal"_s) ? u"Decals"_s
                      : key.startsWith(u"uniformTop"_s) ? u"Top"_s
                      : key.startsWith(u"uniformBottom"_s) ? u"Shorts"_s
                      : key.startsWith(u"uniformSocks"_s) || key.startsWith(u"sock"_s) ? u"Socks"_s
                      : key.startsWith(u"number"_s) || key.startsWith(u"name"_s) || key.startsWith(u"playerName"_s) ? u"Numbers & Names"_s
                      : u"Jersey"_s;
        v = m;
    }
    return out;
}

QVariantList R25SaveEditorManager::playerKits(int player) const {
    QVariantList out;
    const int id = playerId(player);
    if (id <= 0)
        return out;
    for (int t = 0; t < teamCount(); ++t) {
        if (!rosterIds(t).contains(id))
            continue;
        const QString team = clubName(clubId(t));
        for (const QVariant& u : jerseys(t).value(u"uniforms"_s).toList()) {
            const QVariantMap uniform = u.toMap();
            if (uniform.value(u"hidden"_s).toBool())
                continue;
            const int index = uniform.value(u"index"_s).toInt();
            QVariantMap options;   // The kit options, a colour as its _r / _g / _b.
            for (const QVariant& f : jerseyFields(t, index)) {
                const QVariantMap m = f.toMap();
                const QString name = m.value(u"name"_s).toString();
                if (!name.startsWith(u"uniform"_s) && !name.contains(u"PatternLayer"_s))   // (topPatternLayer01, ...)
                    continue;
                if (m.value(u"kind"_s).toString() == u"colour"_s) {
                    const uint rgb = m.value(u"value"_s).toString().mid(1, 6).toUInt(nullptr, 16);
                    options.insert(name + u"_r"_s, int((rgb >> 16) & 0xFF));
                    options.insert(name + u"_g"_s, int((rgb >> 8) & 0xFF));
                    options.insert(name + u"_b"_s, int(rgb & 0xFF));
                } else {
                    options.insert(name, m.value(u"value"_s).toDouble());
                }
            }
            if (options.contains(u"uniformTop"_s))
                out << QVariantMap{{u"team"_s, t}, {u"uniform"_s, index},
                                   {u"name"_s, u"%1 - %2"_s.arg(team, uniform.value(u"name"_s).toString())},
                                   {u"options"_s, options}};
        }
    }
    return out;
}

bool R25SaveEditorManager::setJerseyField(int team, const QString& key, const QVariant& value) {
    const QStringList parts = key.split(u':');
    const qsizetype at = clubAt(team);
    if (at < 0 || parts.size() != 3 || parts.at(0) != u"j"_s)
        return false;
    const Ref j = resolve({at, m_clubArray.type, 0, 1, 0}, clubPrefix() + u"@cb5d8166#%1"_s.arg(parts.at(1).toInt()));
    const Ref config = resolve(j, u"m_config"_s);
    return config.ok() && setObjectField(config.at, config.type, parts.at(2), value);
}

// =================================================================================================================
// Career pages
// =================================================================================================================

QVariantList R25SaveEditorManager::careerItems() const {
    QVariantList out;
    if (!m_loaded || !m_career)
        return out;
    const Ref root = rootRef();
    const bool player = readInt(resolve(root, u"baseSchema.m_user.m_isPlayer"_s).at, 1) != 0;
    const int club = int(readInt(resolve(root, u"baseSchema.m_user.m_coachClubId"_s).at, 4));
    const auto item = [](int i, const QString& key, const QString& title, const QString& subtitle, const QStringList& tabs) {
        return QVariantMap{{u"index"_s, i}, {u"key"_s, key}, {u"title"_s, title}, {u"subtitle"_s, subtitle}, {u"tabs"_s, tabs}};
    };
    const int retired = int(readInt(resolve(root, u"m_retirement.m_pendingRetirementsCount"_s).at, 2));
    out << item(0, u"settings"_s, u"Career Settings"_s,
                (player ? u"Player career"_s : u"Coach career"_s) + u"  ·  %1 season"_s.arg(m_careerYear), {u"Settings"_s});
    out << item(1, u"selection"_s, u"Team & Player Selection"_s, clubName(club), {u"Selection"_s});
    out << item(2, u"status"_s, u"Player Status"_s, u"%1 injured or suspended"_s.arg(statusRows().size()), {u"Player Status"_s});
    out << item(3, u"contracts"_s, u"Player Contracts"_s, u"%1 contract changes"_s.arg(contractRows().size()), {u"Contracts"_s});
    out << item(4, u"retirements"_s, u"Retirements"_s, u"%1 players"_s.arg(retired), {u"Retirements"_s});
    out << item(5, u"competitions"_s, u"Competitions"_s, u"Ladders and fixtures"_s, {u"Ladder"_s, u"Fixtures"_s});
    return out;
}

QVariantList R25SaveEditorManager::statusRows() const {
    QVariantList out;
    if (!m_career)
        return out;
    const Ref players = resolve(rootRef(), u"baseSchema.m_players"_s);
    const Ref arr = child(players, u"@7adc0911"_s);
    const Member* am = member(players.type, 0x7adc0911u);
    if (!arr.ok() || !am)
        return out;
    const int count = qMin<int>(int(readInt(child(players, u"m_ineligibleCount"_s).at, 2)), am->count);
    static const QStringList severity = {QString(), u"Light"_s, u"Minor"_s, u"Medium"_s, u"Large"_s, u"Serious"_s};
    for (int i = 0; i < count; ++i) {
        const Ref e{arr.at + qsizetype(i) * arr.size, arr.type, 0, 1, 0};
        const int id = int(readInt(resolve(e, u"id"_s).at, 4));
        const Ref reasonRef = resolve(e, u"reason"_s);
        const int reason = int(readInt(reasonRef.at, qBound(1, reasonRef.size, 4), true));
        const int duration = int(readInt(resolve(e, u"duration"_s).at, 2));
        const int a = int(readInt(resolve(e, u"additionalA"_s).at, 2));
        const int b = int(readInt(resolve(e, u"additionalB"_s).at, 2));
        const QVariantMap info = playerInfo(id);
        out << QVariantMap{{u"index"_s, i}, {u"id"_s, id}, {u"name"_s, info.value(u"name"_s)}, {u"role"_s, info.value(u"role"_s)},
                           {u"rating"_s, info.value(u"rating"_s)}, {u"reason"_s, reason},
                           {u"reasonName"_s, kStatusReasons.value(reason, u"(%1)"_s.arg(reason))},
                           {u"duration"_s, duration}, {u"unit"_s, reason == 3 ? QString() : u"days"_s},
                           {u"detail"_s, reason == 1 ? severity.value(b, u"Severity %1"_s.arg(b)) + u" (type %1)"_s.arg(a) : QString()},
                           {u"playerIndex"_s, info.value(u"playerIndex"_s, -1)}};
    }
    return out;
}

bool R25SaveEditorManager::removeStatus(int index) {
    if (!m_career)
        return false;
    const Ref players = resolve(rootRef(), u"baseSchema.m_players"_s);
    const Ref arr = child(players, u"@7adc0911"_s);
    const Ref countRef = child(players, u"m_ineligibleCount"_s);
    const int count = int(readInt(countRef.at, 2));
    if (!arr.ok() || index < 0 || index >= count)
        return false;
    const qsizetype from = arr.at + qsizetype(index + 1) * arr.size, to = arr.at + qsizetype(index) * arr.size;
    std::memmove(m_data.data() + to, m_data.constData() + from, size_t(qsizetype(count - index - 1) * arr.size));
    std::memset(m_data.data() + arr.at + qsizetype(count - 1) * arr.size, 0, size_t(arr.size));
    writeInt(countRef.at, 2, count - 1);
    edited();
    return true;
}

QVariantList R25SaveEditorManager::contractRows() const {
    QVariantList out;
    if (!m_career)
        return out;
    const Ref rec = resolve(rootRef(), u"m_recruiting"_s);
    const Ref arr = child(rec, u"@c41b7a94"_s);
    if (!arr.ok())
        return out;
    const int count = int(readInt(child(rec, u"m_transfersPendingCount"_s).at, 2));
    for (int i = 0; i < count; ++i) {
        const Ref e{arr.at + qsizetype(i) * arr.size, arr.type, 0, 1, 0};
        const int id = int(readInt(resolve(e, u"playerId"_s).at, 4));
        const int from = int(readInt(resolve(e, u"fromClubId"_s).at, 4));
        const int to = int(readInt(resolve(e, u"toClubId"_s).at, 4));
        const QVariantMap info = playerInfo(id);
        const int p = info.value(u"playerIndex"_s).toInt();
        const FieldDef* cur = playerDef(u"contractExpires"_s);
        out << QVariantMap{{u"index"_s, i}, {u"id"_s, id}, {u"name"_s, info.value(u"name"_s)}, {u"role"_s, info.value(u"role"_s)},
                           {u"rating"_s, info.value(u"rating"_s)},
                           {u"currentContract"_s, p >= 0 && cur ? fieldValue(playerAt(p), *cur).toInt() : 0},
                           {u"currentTeam"_s, from}, {u"currentTeamName"_s, clubName(from)}, {u"newTeam"_s, to},
                           {u"newTeamName"_s, clubName(to)},
                           {u"newContract"_s, int(readInt(resolve(e, u"contract.expiresAtEndOfYear"_s).at, 2))},
                           {u"newSalary"_s, int(readInt(resolve(e, u"contract.amountPerYear"_s).at, 4))},
                           {u"playerIndex"_s, p}};
    }
    return out;
}

bool R25SaveEditorManager::removeContract(int index) {
    if (!m_career)
        return false;
    const Ref rec = resolve(rootRef(), u"m_recruiting"_s);
    const Ref arr = child(rec, u"@c41b7a94"_s);
    const Ref countRef = child(rec, u"m_transfersPendingCount"_s);
    const int count = int(readInt(countRef.at, 2));
    if (!arr.ok() || index < 0 || index >= count)
        return false;
    const qsizetype from = arr.at + qsizetype(index + 1) * arr.size, to = arr.at + qsizetype(index) * arr.size;
    std::memmove(m_data.data() + to, m_data.constData() + from, size_t(qsizetype(count - index - 1) * arr.size));
    std::memset(m_data.data() + arr.at + qsizetype(count - 1) * arr.size, 0, size_t(arr.size));
    writeInt(countRef.at, 2, count - 1);
    edited();
    return true;
}

QVariantList R25SaveEditorManager::retirementRows() const {
    QVariantList out;
    if (!m_career)
        return out;
    const Ref ret = resolve(rootRef(), u"m_retirement"_s);
    const Ref arr = child(ret, u"@0fc6596a"_s);
    if (!arr.ok())
        return out;
    const int count = qMin(1024, int(readInt(child(ret, u"m_pendingRetirementsCount"_s).at, 2)));
    for (int i = 0; i < count; ++i) {
        const Ref e{arr.at + qsizetype(i) * arr.size, arr.type, 0, 1, 0};
        const int id = int(readInt(resolve(e, u"playerId"_s).at, 4));
        const QVariantMap info = playerInfo(id);
        out << QVariantMap{{u"index"_s, i}, {u"id"_s, id}, {u"name"_s, info.value(u"name"_s)}, {u"role"_s, info.value(u"role"_s)},
                           {u"rating"_s, info.value(u"rating"_s)}, {u"age"_s, info.value(u"age"_s)},
                           {u"reason"_s, int(readInt(resolve(e, u"reason"_s).at, 1))},
                           {u"playerIndex"_s, info.value(u"playerIndex"_s, -1)}};
    }
    return out;
}

QVariantMap R25SaveEditorManager::retirementDate() const {
    const Ref d = resolve(rootRef(), u"m_retirement.m_nextRetirementTick"_s);
    return {{u"year"_s, int(readInt(resolve(d, u"year"_s).at, 2))}, {u"month"_s, int(readInt(resolve(d, u"month"_s).at, 1))},
            {u"day"_s, int(readInt(resolve(d, u"day"_s).at, 1))}};
}

bool R25SaveEditorManager::setRetirementReason(int index, int reason) {
    if (!m_career)
        return false;
    const Ref ret = resolve(rootRef(), u"m_retirement"_s);
    const Ref arr = child(ret, u"@0fc6596a"_s);
    const int count = int(readInt(child(ret, u"m_pendingRetirementsCount"_s).at, 2));
    if (!arr.ok() || index < 0 || index >= count)
        return false;
    writeInt(resolve({arr.at + qsizetype(index) * arr.size, arr.type, 0, 1, 0}, u"reason"_s).at, 1, reason);
    edited();
    return true;
}

bool R25SaveEditorManager::removeRetirement(int index) {
    if (!m_career)
        return false;
    const Ref ret = resolve(rootRef(), u"m_retirement"_s);
    const Ref arr = child(ret, u"@0fc6596a"_s);
    const Ref countRef = child(ret, u"m_pendingRetirementsCount"_s);
    const int count = int(readInt(countRef.at, 2));
    if (!arr.ok() || index < 0 || index >= count)
        return false;
    const qsizetype from = arr.at + qsizetype(index + 1) * arr.size, to = arr.at + qsizetype(index) * arr.size;
    std::memmove(m_data.data() + to, m_data.constData() + from, size_t(qsizetype(count - index - 1) * arr.size));
    std::memset(m_data.data() + arr.at + qsizetype(count - 1) * arr.size, 0, size_t(arr.size));
    writeInt(countRef.at, 2, count - 1);
    edited();
    return true;
}

// =================================================================================================================
// Competitions
// =================================================================================================================

// Each of root.m_competitions' slots is u8 competition id + a buffer holding one of the competition layouts (a type
// with a "competition" member). The layout is the one whose stages (members holding a fixture config) all read as
// stages: two u16 count + list pairs (the match list first), then the stage's name.
void R25SaveEditorManager::buildStages() {
    m_stages.clear();
    if (!m_career)
        return;
    const Ref comps = resolve(rootRef(), u"m_competitions"_s);
    if (!comps.ok())
        return;
    int competitionType = -1, configType = -1;
    QList<QPair<int, quint32>> layouts;   // (type, offset of its competition)
    for (int t = 0; t < m_types.size(); ++t)
        for (const auto& mList = m_types.at(t).members; const Member& m : mList)
            if (m.name == u"competition"_s && m.type >= 0) {
                layouts << qMakePair(t, m.off);
                competitionType = m.type;
            }
    if (competitionType < 0)
        return;
    if (const Member* fc = member(competitionType, u"fixtureConfig"_s))
        configType = fc->type;
    const auto stageMembers = [&](int type) {
        QList<const Member*> out;
        for (const auto& mList = m_types.at(type).members; const Member& m : mList) {
            if (m.type < 0 || m.type == competitionType)
                continue;
            for (const auto& sList = m_types.at(m.type).members; const Member& s : sList)
                if (s.type == configType && configType >= 0) {
                    out << &m;
                    break;
                }
        }
        std::sort(out.begin(), out.end(), [](const Member* a, const Member* b) { return a->off < b->off; });
        return out;
    };
    // A stage's match list and name: members sorted by offset - u16 count, u16 list, u16 count, u16 list, bool, name.
    const auto readStage = [&](qsizetype at, int type, QList<int>* matches, QString* name, qsizetype* config) {
        QList<Member> ms = m_types.at(type).members;
        std::sort(ms.begin(), ms.end(), [](const Member& a, const Member& b) { return a.off < b.off; });
        if (ms.size() < 6 || ms.at(0).kind != 0xFDED || ms.at(1).kind != 0xFDED)
            return false;
        const int count = int(readInt(at + ms.at(0).off, 2));
        if (count > ms.at(1).count)
            return false;
        QList<int> list;
        for (int i = 0; i < count; ++i) {
            const int m = int(readInt(at + ms.at(1).off + 2 * i, 2));
            if (m >= m_matchArray.count && m_matchArray.count > 0)
                return false;
            list << m;
        }
        QString text;
        for (const Member& m : std::as_const(ms))
            if (m.kind == 0xFDEB && m.count == 64) {
                const QByteArray raw = m_data.mid(at + m.off, 64);
                const int end = int(raw.indexOf('\0'));
                if (end <= 0)
                    return false;
                for (int i = 0; i < 64; ++i)
                    if ((i < end && (uchar(raw.at(i)) < 32 || uchar(raw.at(i)) > 126)) || (i > end && raw.at(i) != 0))
                        return false;
                text = QString::fromLatin1(raw.left(end));
                break;
            }
        if (text.isEmpty() || !(text.at(0).isUpper() || text.at(0).isDigit()))
            return false;   // (Rugby 25: a layout that isn't the slot's reads part of a name.)
        *matches = list;
        *name = text;
        *config = -1;
        for (const Member& m : std::as_const(ms))
            if (m.type == configType)
                *config = at + m.off;
        return true;
    };

    // Slot order (the members by offset).
    QList<Member> compSlots = m_types.at(comps.type).members;
    std::sort(compSlots.begin(), compSlots.end(), [](const Member& a, const Member& b) { return a.off < b.off; });
    for (int s = 0; s < compSlots.size(); ++s) {
        const Member& slot = compSlots.at(s);
        const qsizetype at = comps.at + slot.off;
        const int compId = quint8(m_data.at(at));
        const qsizetype buffer = at + 1;
        const Member* idMember = member(competitionType, u"id"_s);
        const Member* nameMember = member(competitionType, u"m_competitionDisplayName"_s);
        const Member* keyMember = member(competitionType, u"name"_s);
        QList<Stage> best;
        for (const auto& [type, compOff] : std::as_const(layouts)) {
            const qsizetype c = buffer + compOff;
            if (!idMember || quint8(m_data.at(c + idMember->off)) != compId)
                continue;
            QList<Stage> stages;
            bool ok = true;
            for (const auto& mList = stageMembers(type); const Member* m : mList) {
                Stage st;
                if (!readStage(buffer + m->off, m->type, &st.matches, &st.stageName, &st.config)) {
                    ok = false;
                    break;
                }
                st.compSlot = s;
                st.comp = slot.name;
                QString display = nameMember ? readText(c + nameMember->off, nameMember->count) : QString();
                if (display.isEmpty() && keyMember)
                    display = pretty(readText(c + keyMember->off, keyMember->count));
                st.name = display + u" - "_s + st.stageName;
                st.finals = st.stageName.contains(u"Final"_s, Qt::CaseInsensitive);
                // A stage's own points are zero unless it overrides the competition's (competition.fixtureConfig).
                if (const Member* fc = member(competitionType, u"fixtureConfig"_s);
                    fc && (st.config < 0 || m_data.at(st.config) == 0))
                    st.config = c + fc->off;
                stages << st;
            }
            if (ok && stages.size() > best.size())
                best = stages;
        }
        for (const Stage& st : std::as_const(best))
            if (!st.matches.isEmpty())
                m_stages << st;
    }
}

QVariantMap R25SaveEditorManager::readMatch(int match) const {
    QVariantMap m;
    if (!m_matchArray.ok() || match < 0 || match >= m_matchArray.count)
        return m;
    const Ref r{m_matchArray.at + qsizetype(match) * m_matchSize, m_matchArray.type, 0, 1, 0};
    const auto num = [&](const QString& path, int size) { return int(readInt(resolve(r, path).at, size)); };
    m[u"round"_s] = num(u"roundIndex"_s, 1);
    m[u"home"_s] = num(u"home"_s, 2);
    m[u"away"_s] = num(u"away"_s, 2);
    m[u"ground"_s] = num(u"ground"_s, 1);
    m[u"year"_s] = num(u"m_date.year"_s, 2);
    m[u"month"_s] = num(u"m_date.month"_s, 1);
    m[u"day"_s] = num(u"m_date.day"_s, 1);
    m[u"hour"_s] = num(u"m_date.hour"_s, 1);
    m[u"minute"_s] = num(u"m_date.minute"_s, 1);
    // isComplete is uninitialised (0x7F) in a match that hasn't been played: resultSet says it has.
    m[u"played"_s] = num(u"resultSet"_s, 1) == 1 && num(u"m_result.isComplete"_s, 1) == 1;
    m[u"homeScore"_s] = num(u"m_result.m_home.statistics.score"_s, 2);
    m[u"awayScore"_s] = num(u"m_result.m_away.statistics.score"_s, 2);
    return m;
}

QString R25SaveEditorManager::stadiumName(int ground, int homeClubId) const {
    if (ground >= 5)
        return R25Lists::stadiums().value(ground - 5, u"Stadium %1"_s.arg(ground));
    // Below 5: the home club's ground. Rugby 25 saves 2 for every club fixture played at home (not a slot: the
    // clubs' other slots are unused, Stade de France), so it's the club's first home ground.
    const int c = m_clubById.value(homeClubId, -1);
    if (c >= 0) {
        const FieldDef* level = teamDef(u"homeGrounds#%1:stadiumId"_s.arg(0));
        if (level) {
            const QString custom = Rl26UserContent::customStadiumName(m_path, quint32(readInt(clubAt(c) + level->rel, 4)));
            if (!custom.isEmpty())
                return custom;
        }
        const FieldDef* d = teamDef(u"homeGrounds#%1:stadium"_s.arg(0));
        if (d) {
            const int s = fieldValue(clubAt(c), *d).toInt();
            if (s >= 5)
                return R25Lists::stadiums().value(s - 5);
        }
    }
    return u"Home ground"_s;
}

QVariantList R25SaveEditorManager::ladderComps() const {
    QVariantList out;
    for (int i = 0; i < m_stages.size(); ++i) {
        const Stage& st = m_stages.at(i);
        if (st.finals || st.stageName.contains(u"Pre"_s, Qt::CaseInsensitive))
            continue;
        out << QVariantMap{{u"index"_s, i}, {u"name"_s, st.name}, {u"logoUrl"_s, competitionLogoUrl(st.comp)}};
    }
    return out;
}

QVariantList R25SaveEditorManager::ladderRows(int comp) const {
    QVariantList out;
    if (comp < 0 || comp >= m_stages.size())
        return out;
    const Stage& st = m_stages.at(comp);
    // The stage's fixture config: points for a win, bye, draw and loss, the finals qualifiers, the finals type and
    // the bonus point system.
    int win = 4, bye = 0, draw = 2, loss = 0, top = 8, bonusSystem = 1;
    if (st.config >= 0) {
        win = quint8(m_data.at(st.config));
        bye = quint8(m_data.at(st.config + 1));
        draw = quint8(m_data.at(st.config + 2));
        loss = quint8(m_data.at(st.config + 3));
        top = quint8(m_data.at(st.config + 4));
        bonusSystem = quint8(m_data.at(st.config + 6));
    }
    // A side's tries in a match (the team stats don't keep them; its players' stats do).
    const auto tries = [this](int match, const QString& side) {
        const Ref r{m_matchArray.at + qsizetype(match) * m_matchSize, m_matchArray.type, 0, 1, 0};
        const Ref team = resolve(r, u"m_result."_s + side);
        const Ref players = resolve(team, u"@069ca1ff"_s);
        const Ref stats = players.ok() ? resolve({players.at, players.type, 0, 1, 0}, u"statisticsStored.tries"_s) : Ref{};
        if (!stats.ok())
            return 0;
        const qsizetype rel = stats.at - players.at;
        const int count = qMin(int(readInt(resolve(team, u"playersCount"_s).at, 2)), players.count);
        int n = 0;
        for (int k = 0; k < count; ++k)
            n += int(readInt(players.at + qsizetype(k) * players.size + rel, 2));
        return n;
    };
    // The bonus points (the game's, checked against its Top 14 ladder): 1 = a point for 4 or more tries and for a
    // loss by 7 or less; 2 (Top 14 / Pro D2) = a point for a win by 3 or more tries more than the opponent and for a
    // loss by 5 or less; 3 (Super Rugby) = a win by 3 or more tries more, or a loss by 7 or less. 0 = none.
    const auto bonus = [bonusSystem](int score, int against, int triesFor, int triesAgainst) {
        int b = 0;
        switch (bonusSystem) {
        case 1:
            b += triesFor >= 4 ? 1 : 0;
            b += score < against && against - score <= 7 ? 1 : 0;
            break;
        case 2:
            b += score > against && triesFor - triesAgainst >= 3 ? 1 : 0;
            b += score < against && against - score <= 5 ? 1 : 0;
            break;
        case 3:
            b += score > against && triesFor - triesAgainst >= 3 ? 1 : 0;
            b += score < against && against - score <= 7 ? 1 : 0;
            break;
        default:
            break;
        }
        return b;
    };
    struct Row { int id = 0, played = 0, wins = 0, draws = 0, lost = 0, byes = 0, bonus = 0, pf = 0, pa = 0, hw = 0, hl = 0, aw = 0, al = 0;
                 QString form; };
    QHash<int, Row> rows;
    QSet<int> roundsPlayed;
    QHash<int, QSet<int>> teamRounds;
    // By round, so the form reads oldest to newest.
    QList<QPair<int, int>> order;   // (round, match)
    for (int m : std::as_const(st.matches))
        order << qMakePair(readMatch(m).value(u"round"_s).toInt(), m);
    std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& [orderRound, m] : std::as_const(order)) {
        Q_UNUSED(orderRound);
        const QVariantMap x = readMatch(m);
        const int h = x.value(u"home"_s).toInt(), a = x.value(u"away"_s).toInt();
        rows[h].id = h;
        rows[a].id = a;
        if (!x.value(u"played"_s).toBool())
            continue;
        const int round = x.value(u"round"_s).toInt();
        roundsPlayed.insert(round);
        teamRounds[h].insert(round);
        teamRounds[a].insert(round);
        const int hs = x.value(u"homeScore"_s).toInt(), as = x.value(u"awayScore"_s).toInt();
        Row& rh = rows[h];
        Row& ra = rows[a];
        ++rh.played;
        ++ra.played;
        rh.pf += hs; rh.pa += as;
        ra.pf += as; ra.pa += hs;
        if (hs > as) { ++rh.wins; ++ra.lost; ++rh.hw; ++ra.al; rh.form += u'W'; ra.form += u'L'; }
        else if (hs < as) { ++ra.wins; ++rh.lost; ++ra.aw; ++rh.hl; rh.form += u'L'; ra.form += u'W'; }
        else { ++rh.draws; ++ra.draws; rh.form += u'D'; ra.form += u'D'; }
        if (bonusSystem > 0) {
            const int ht = tries(m, u"m_home"_s), at = tries(m, u"m_away"_s);
            rh.bonus += bonus(hs, as, ht, at);
            ra.bonus += bonus(as, hs, at, ht);
        }
    }
    QList<Row> list;
    for (Row r : std::as_const(rows)) {
        r.byes = qMax(0, int(roundsPlayed.size()) - int(teamRounds.value(r.id).size()));
        list << r;
    }
    const auto pts = [&](const Row& r) { return r.wins * win + r.draws * draw + r.lost * loss + r.byes * bye + r.bonus; };
    std::sort(list.begin(), list.end(), [&](const Row& a, const Row& b) {
        if (pts(a) != pts(b)) return pts(a) > pts(b);
        if (a.pf - a.pa != b.pf - b.pa) return a.pf - a.pa > b.pf - b.pa;
        return a.pf > b.pf;
    });
    for (int i = 0; i < list.size(); ++i) {
        const Row& r = list.at(i);
        const int t = m_clubById.value(r.id, -1);
        out << QVariantMap{{u"pos"_s, i + 1}, {u"id"_s, r.id}, {u"teamIndex"_s, t}, {u"name"_s, clubName(r.id)},
                           {u"logoUrl"_s, t >= 0 ? teamLogoUrl(t) : QString()},
                           {u"abbreviation"_s, t >= 0 ? fieldValue(clubAt(t), safe(teamDef(u"hudName"_s))) : QVariant()},
                           {u"colour"_s, t >= 0 ? fieldValue(clubAt(t), safe(teamDef(u"primaryRGBColour"_s))) : QVariant()},
                           {u"played"_s, r.played}, {u"points"_s, pts(r)}, {u"wins"_s, r.wins}, {u"draws"_s, r.draws},
                           {u"lost"_s, r.lost}, {u"byes"_s, r.byes}, {u"bonus"_s, r.bonus}, {u"for"_s, r.pf}, {u"against"_s, r.pa},
                           {u"diff"_s, r.pf - r.pa}, {u"home"_s, u"%1-%2"_s.arg(r.hw).arg(r.hl)},
                           {u"away"_s, u"%1-%2"_s.arg(r.aw).arg(r.al)}, {u"form"_s, r.form.right(5)},
                           {u"finals"_s, i < top}};
    }
    return out;
}

QVariantList R25SaveEditorManager::fixtureStages() const {
    QVariantList out;
    for (int i = 0; i < m_stages.size(); ++i)
        out << QVariantMap{{u"index"_s, i}, {u"name"_s, m_stages.at(i).name}, {u"logoUrl"_s, competitionLogoUrl(m_stages.at(i).comp)}};
    return out;
}

QStringList R25SaveEditorManager::fixtureRounds(int stage) const {
    QStringList out;
    if (stage < 0 || stage >= m_stages.size())
        return out;
    QList<int> rounds;
    for (const auto& mList = m_stages.at(stage).matches; int m : mList) {
        const int r = readMatch(m).value(u"round"_s).toInt();
        if (!rounds.contains(r))
            rounds << r;
    }
    std::sort(rounds.begin(), rounds.end());
    const bool finals = m_stages.at(stage).finals;
    for (int i = 0; i < rounds.size(); ++i)
        out << (finals ? u"Week %1"_s.arg(i + 1) : u"Round %1"_s.arg(i + 1));
    return out;
}

QVariantList R25SaveEditorManager::fixtureRows(int stage, int round) const {
    QVariantList out;
    if (stage < 0 || stage >= m_stages.size())
        return out;
    QList<int> rounds;
    for (const auto& mList = m_stages.at(stage).matches; int m : mList) {
        const int r = readMatch(m).value(u"round"_s).toInt();
        if (!rounds.contains(r))
            rounds << r;
    }
    std::sort(rounds.begin(), rounds.end());
    if (round < 0 || round >= rounds.size())
        return out;
    for (const auto& nList = m_stages.at(stage).matches; int n : nList) {
        const QVariantMap m = readMatch(n);
        if (m.value(u"round"_s).toInt() != rounds.at(round))
            continue;
        const int h = m_clubById.value(m.value(u"home"_s).toInt(), -1);
        const int a = m_clubById.value(m.value(u"away"_s).toInt(), -1);
        const auto team = [this](int t, const char* key) { return t >= 0 ? fieldValue(clubAt(t), safe(teamDef(QString::fromLatin1(key)))) : QVariant(); };
        out << QVariantMap{{u"home"_s, clubName(m.value(u"home"_s).toInt())}, {u"away"_s, clubName(m.value(u"away"_s).toInt())},
                           {u"homeIndex"_s, h}, {u"awayIndex"_s, a},
                           {u"homeLogoUrl"_s, h >= 0 ? teamLogoUrl(h) : QString()}, {u"awayLogoUrl"_s, a >= 0 ? teamLogoUrl(a) : QString()},
                           {u"homeAbbreviation"_s, team(h, "hudName")}, {u"awayAbbreviation"_s, team(a, "hudName")},
                           {u"homeColour"_s, team(h, "primaryRGBColour")}, {u"awayColour"_s, team(a, "primaryRGBColour")},
                           {u"played"_s, m.value(u"played"_s)}, {u"homeScore"_s, m.value(u"homeScore"_s)},
                           {u"awayScore"_s, m.value(u"awayScore"_s)},
                           {u"stadium"_s, stadiumName(m.value(u"ground"_s).toInt(), m.value(u"home"_s).toInt())},
                           {u"match"_s, n},
                           {u"date"_s, m.value(u"year"_s).toInt() > 0 ? u"%1/%2/%3"_s.arg(m.value(u"day"_s).toInt(), 2, 10, QChar(u'0'))
                                                                           .arg(m.value(u"month"_s).toInt(), 2, 10, QChar(u'0')).arg(m.value(u"year"_s).toInt()) : QString()},
                           {u"time"_s, u"%1:%2"_s.arg(m.value(u"hour"_s).toInt(), 2, 10, QChar(u'0')).arg(m.value(u"minute"_s).toInt(), 2, 10, QChar(u'0'))}};
    }
    return out;
}

// The game's match summary and player stats (rugby union), in place of build()'s league ones. Team: territory
// (the other side's time in its defensive half), possession, metres gained, scrums, rucks, lineouts, mauls, tackles
// and penalties conceded are the team's stats; the tries, goals, kick metres, line breaks, missed tackles and
// handling errors its players'. The players' columns are the game's (MINS AR P T MT TB LB K KMG TA HE PC TRIES C FG
// PG; AR is the distance they travelled).
namespace {
void unionStats(QVariantMap& out, const CareerMatch::Team& home, const CareerMatch::Team& away) {
    using CareerMatch::sum;
    QVariantList rows;
    const auto row = [&rows](const QString& label, double h, double a, const QString& hs = {}, const QString& as = {},
                             const QString& style = {}) {
        const double total = h + a;
        QVariantMap r{{u"label"_s, label}, {u"home"_s, hs.isEmpty() ? QString::number(h) : hs},
                      {u"away"_s, as.isEmpty() ? QString::number(a) : as}, {u"share"_s, total > 0 ? h / total : 0.5}};
        if (!style.isEmpty())
            r[u"style"_s] = style;
        rows << r;
    };
    const auto team = [](const CareerMatch::Team& t, const char* k) { return t.t.value(QString::fromLatin1(k)); };
    const auto percent = [&row](const QString& label, int h, int a) {
        const int total = h + a;
        const int hp = total > 0 ? int(std::lround(h * 100.0 / total)) : 50;
        row(label, h, a, u"%1%"_s.arg(hp), u"%1%"_s.arg(100 - hp), u"split"_s);
    };
    row(u"Score"_s, home.score, away.score);
    row(u"Tries"_s, sum(home, "tries"), sum(away, "tries"));
    row(u"Conversions"_s, sum(home, "conversions"), sum(away, "conversions"),
        u"%1/%2"_s.arg(sum(home, "conversions")).arg(sum(home, "conversionAttempts")),
        u"%1/%2"_s.arg(sum(away, "conversions")).arg(sum(away, "conversionAttempts")));
    row(u"Penalty Goals"_s, sum(home, "penaltyGoals"), sum(away, "penaltyGoals"),
        u"%1/%2"_s.arg(sum(home, "penaltyGoals")).arg(sum(home, "penaltyGoalAttempts")),
        u"%1/%2"_s.arg(sum(away, "penaltyGoals")).arg(sum(away, "penaltyGoalAttempts")));
    row(u"Drop Goals"_s, sum(home, "fieldGoals"), sum(away, "fieldGoals"));
    percent(u"Territory"_s, team(away, "timeInDefensiveHalf"), team(home, "timeInDefensiveHalf"));
    percent(u"Possession"_s, team(home, "timeInPossession"), team(away, "timeInPossession"));
    row(u"Metres Gained"_s, team(home, "runMetresGained"), team(away, "runMetresGained"));
    row(u"Kick Metres Gained"_s, sum(home, "kickMetresGained"), sum(away, "kickMetresGained"));
    row(u"Line Breaks"_s, sum(home, "lineBreaks"), sum(away, "lineBreaks"));
    row(u"Tackles"_s, team(home, "tackles"), team(away, "tackles"));
    row(u"Missed Tackles"_s, sum(home, "missedTackles"), sum(away, "missedTackles"));
    row(u"Penalties Conceded"_s, team(home, "penaltiesConceded"), team(away, "penaltiesConceded"));
    row(u"Handling Errors"_s, sum(home, "handlingErrors"), sum(away, "handlingErrors"));
    row(u"Lineout Wins"_s, team(home, "lineoutsWon"), team(away, "lineoutsWon"));
    row(u"Scrum Wins"_s, team(home, "scrumsWon"), team(away, "scrumsWon"));
    row(u"Ruck Wins"_s, team(home, "rucksWon"), team(away, "rucksWon"));
    row(u"Maul Wins"_s, team(home, "maulsWon"), team(away, "maulsWon"));
    row(u"Yellow Cards"_s, sum(home, "yellowCards"), sum(away, "yellowCards"));
    row(u"Red Cards"_s, sum(home, "redCards"), sum(away, "redCards"));
    out[u"rows"_s] = rows;

    out[u"scorerKinds"_s] = QVariantList{QVariantList{u"Tries"_s, u"tries"_s}, QVariantList{u"Conversions"_s, u"conversions"_s},
                                         QVariantList{u"Penalty Goals"_s, u"penaltyGoals"_s},
                                         QVariantList{u"Drop Goals"_s, u"fieldGoals"_s}};
    // [title, key, width] as the QML's columns.
    const auto col = [](const QString& title, const QString& key, int width) { return QVariantList{title, key, width}; };
    out[u"playerColumns"_s] = QVariantList{
        col(u"#"_s, u"shirt"_s, 34), col(u"Player"_s, u"name"_s, -1), col(u"Rating"_s, u"rating"_s, 56),
        col(u"Mins"_s, u"minutes"_s, 40), col(u"AR"_s, u"distance"_s, 38), col(u"P"_s, u"passes"_s, 32),
        col(u"T"_s, u"tackles"_s, 32), col(u"MT"_s, u"missed"_s, 32), col(u"TB"_s, u"tackleBreaks"_s, 32),
        col(u"LB"_s, u"lineBreaks"_s, 32), col(u"K"_s, u"kicks"_s, 32), col(u"KMG"_s, u"kickMetres"_s, 42),
        col(u"TA"_s, u"tryAssists"_s, 32), col(u"HE"_s, u"handlingErrors"_s, 32), col(u"PC"_s, u"penaltiesConceded"_s, 32),
        col(u"Tries"_s, u"tries"_s, 40), col(u"C"_s, u"conversions"_s, 32), col(u"FG"_s, u"fieldGoals"_s, 32),
        col(u"PG"_s, u"penaltyGoals"_s, 32)};
    // The players' extra stats, and their shirts by lineup slot (1-15 the starters, 16-23 the bench).
    const auto extend = [&out](const char* key, const CareerMatch::Team& t) {
        QHash<int, const CareerMatch::Player*> byId;
        for (const CareerMatch::Player& p : t.players)
            byId.insert(p.id, &p);
        QVariantList list = out.value(QString::fromLatin1(key)).toList();
        for (QVariant& v : list) {
            QVariantMap m = v.toMap();
            if (const CareerMatch::Player* p = byId.value(m.value(u"id"_s).toInt())) {
                const auto s = [p](const char* k) { return p->s.value(QString::fromLatin1(k)); };
                m[u"distance"_s] = s("distanceTravelledTotal");
                m[u"passes"_s] = s("passes");
                m[u"tackleBreaks"_s] = s("tackleBreaks");
                m[u"kicks"_s] = s("kicksInPlay");
                m[u"kickMetres"_s] = s("kickMetresGained");
                m[u"handlingErrors"_s] = s("handlingErrors");
                m[u"penaltiesConceded"_s] = s("penaltiesConceded");
            }
            v = m;
        }
        out[QString::fromLatin1(key)] = list;
    };
    extend("homePlayers", home);
    extend("awayPlayers", away);
}
} // namespace

QVariantMap R25SaveEditorManager::matchStats(int stage, int match) const {
    QVariantMap out{{u"ok"_s, false}};
    if (!m_matchArray.ok() || match < 0 || match >= m_matchArray.count)
        return out;
    const Ref r{m_matchArray.at + qsizetype(match) * m_matchSize, m_matchArray.type, 0, 1, 0};
    const QVariantMap m = readMatch(match);
    // The C# editors' stat names.
    static const QHash<QString, QString> playerKeys = {{u"metresRun"_s, u"allRunMetres"_s}, {u"runs"_s, u"allRuns"_s},
                                                       {u"fieldGoalAttempts"_s, u"fieldGoalsAttempts"_s},
                                                       {u"runMetresGained"_s, u"allRunMetres"_s}};
    const auto side = [&](const char* name, int clubIdValue, int score) {
        CareerMatch::Team t;
        t.id = clubIdValue;
        t.teamIndex = m_clubById.value(clubIdValue, -1);
        t.name = clubName(clubIdValue);
        if (t.teamIndex >= 0) {
            const qsizetype c = clubAt(t.teamIndex);
            t.logoUrl = teamLogoUrl(t.teamIndex);
            t.abbreviation = fieldValue(c, safe(teamDef(u"hudName"_s))).toString();
            t.colour = fieldValue(c, safe(teamDef(u"primaryRGBColour"_s))).toString();
            const QString full = t.name, nick = fieldValue(c, safe(teamDef(u"nickname"_s))).toString();
            t.club = nick;
            t.location = full.endsWith(nick) ? full.left(full.size() - nick.size()).trimmed() : full;
        }
        t.score = score;
        const Ref team = resolve(r, u"m_result."_s + QString::fromLatin1(name));
        const Ref stats = resolve(team, u"statistics"_s);
        if (stats.ok())
            for (const auto& memList = m_types.at(stats.type).members; const Member& mem : memList) {
                const int v = int(readInt(stats.at + mem.off, mem.size));
                if (mem.name == u"fieldGoals"_s) t.t.insert(u"fieldgoal"_s, v);
                else if (mem.name == u"missedTackles"_s) t.t.insert(u"missTackles"_s, v);
                else if (mem.name == u"sets"_s) t.t.insert(u"completions"_s, v);   // The C# names: completions = sets,
                else if (mem.name == u"completions"_s) t.t.insert(u"completionAttempts"_s, v);   // ... attempts = completed.
                else t.t.insert(mem.name, v);
            }
        const Ref players = resolve(team, u"@069ca1ff"_s);
        const int count = qMin(int(readInt(resolve(team, u"playersCount"_s).at, 2)), players.ok() ? players.count : 0);
        for (int k = 0; k < count; ++k) {
            const Ref p{players.at + qsizetype(k) * players.size, players.type, 0, 1, 0};
            CareerMatch::Player pl;
            pl.id = int(readInt(resolve(p, u"id"_s).at, 4));
            pl.position = k == 5 ? 6 : k == 6 ? 5 : k;   // build() swaps 6 / 7 (RLL4's order); RL26 keeps shirt order.
            const QVariantMap info = playerInfo(pl.id);
            pl.name = info.value(u"name"_s).toString();
            pl.role = info.value(u"role"_s).toString();
            pl.playerIndex = info.value(u"playerIndex"_s).toInt();
            const Ref s = resolve(p, u"statisticsStored"_s);
            if (s.ok())
                for (const auto& memList = m_types.at(s.type).members; const Member& mem : memList)
                    pl.s.insert(playerKeys.value(mem.name, mem.name), int(readInt(s.at + mem.off, mem.size)));
            t.players << pl;
        }
        return t;
    };
    const CareerMatch::Team home = side("m_home", m.value(u"home"_s).toInt(), m.value(u"homeScore"_s).toInt());
    const CareerMatch::Team away = side("m_away", m.value(u"away"_s).toInt(), m.value(u"awayScore"_s).toInt());
    out = CareerMatch::build(home, away, stadiumName(m.value(u"ground"_s).toInt(), m.value(u"home"_s).toInt()),
                             u"%1/%2/%3"_s.arg(m.value(u"day"_s).toInt(), 2, 10, QChar(u'0')).arg(m.value(u"month"_s).toInt(), 2, 10, QChar(u'0')).arg(m.value(u"year"_s).toInt()),
                             u"%1:%2"_s.arg(m.value(u"hour"_s).toInt(), 2, 10, QChar(u'0')).arg(m.value(u"minute"_s).toInt(), 2, 10, QChar(u'0')), false);
    out[u"played"_s] = m.value(u"played"_s);
    unionStats(out, home, away);
    if (stage >= 0 && stage < m_stages.size()) {
        out[u"competition"_s] = m_stages.at(stage).name.section(u" - "_s, 0, 0);
        out[u"competitionLogoUrl"_s] = competitionLogoUrl(m_stages.at(stage).comp);
        const QStringList rounds = fixtureRounds(stage);
        QList<int> rs;
        for (const auto& nList = m_stages.at(stage).matches; int n : nList) {
            const int x = readMatch(n).value(u"round"_s).toInt();
            if (!rs.contains(x))
                rs << x;
        }
        std::sort(rs.begin(), rs.end());
        out[u"round"_s] = rounds.value(int(rs.indexOf(m.value(u"round"_s).toInt())));
    }
    return out;
}

// =================================================================================================================
// Raw
// =================================================================================================================

int R25SaveEditorManager::recordSize(const QString& kind) const {
    return kind == u"team"_s ? m_clubSize : kind == u"player"_s ? m_playerSize : 0;
}

QString R25SaveEditorManager::recordOffset(const QString& kind, int index) const {
    const qsizetype at = kind == u"team"_s ? clubAt(index) : playerAt(index);
    return at < 0 ? QString() : u"0x"_s + QString::number(at - m_rootAt, 16).toUpper() + u" (in the decoded data: 0x"_s
                                    + QString::number(at, 16).toUpper() + u')';
}

// The rows the Raw tab shows (the same as the other Save / Career Editors): {offset, hex: 16 "XX", known: the bytes
// of mapped fields, text}.
QVariantList R25SaveEditorManager::rawRows(const QString& kind, int index) const {
    QVariantList out;
    const qsizetype at = kind == u"team"_s ? clubAt(index) : playerAt(index);
    const int size = recordSize(kind);
    if (at < 0 || size <= 0 || at + size > m_data.size())
        return out;
    QList<bool> known(size, false);
    for (const FieldDef& d : kind == u"team"_s ? m_teamDefs : m_playerDefs) {
        if (d.rel < 0)
            continue;
        const int bytes = d.kind == u"colour"_s ? 3 : qMax(1, d.size);
        for (qsizetype i = d.rel; i < d.rel + bytes && i < size; ++i)
            known[i] = true;
    }
    out.reserve((size + 15) / 16);
    for (int row = 0; row < size; row += 16) {
        QVariantList hex;
        QVariantList marks;
        QString text;
        for (int i = row; i < qMin(row + 16, size); ++i) {
            const quint8 c = static_cast<quint8>(m_data.at(at + i));
            hex.append(QString::number(c, 16).rightJustified(2, u'0').toUpper());
            marks.append(known.at(i));
            text += (c >= 32 && c < 127) ? QChar(c) : QChar(u'.');
        }
        out.append(QVariantMap{{u"offset"_s, row}, {u"hex"_s, hex}, {u"known"_s, marks}, {u"text"_s, text}});
    }
    return out;
}

bool R25SaveEditorManager::setRawByte(const QString& kind, int index, int offset, int value) {
    const qsizetype at = kind == u"team"_s ? clubAt(index) : playerAt(index);
    if (at < 0 || offset < 0 || offset >= recordSize(kind) || value < 0 || value > 255)
        return false;
    m_data[at + offset] = char(value);
    edited();
    return true;
}

// =================================================================================================================
// Raw Databases (like the C# editors' Raw ... windows: every record a row, edited as text, CSV in / out)
// =================================================================================================================
//
// The mapped player / club fields and the squads. A column's key is the field's ("|r" / "|g" / "|b": a colour's
// part), "#index", "#rosterCount" or "#roster<n>".

QVariantList R25SaveEditorManager::rawTables() const {
    const auto t = [](const char* id, const char* title) {
        return QVariantMap{{u"id"_s, QString::fromLatin1(id)}, {u"title"_s, QString::fromLatin1(title)}, {u"repair"_s, false}};
    };
    return {t("players", "Raw Player Database"), t("teams", "Raw Team Database"), t("teamPlayers", "Raw Team Players")};
}

QList<RawColumn> R25SaveEditorManager::rawColumnsFor(const QString& id) const {
    QList<RawColumn> cols;
    cols << RawColumn{id == u"players"_s ? u"Player Index"_s : u"Team Index"_s, u"#index"_s, true};
    const auto add = [&cols](const FieldDef& d, bool readOnly) {
        if (d.kind == u"none"_s || d.rel < 0)
            return;
        if (d.kind == u"colour"_s) {
            for (const char* part : {"R", "G", "B"})
                cols << RawColumn{d.label + u' ' + QLatin1StringView(part), d.key + u'|' + QString::fromLatin1(part).toLower(), readOnly};
            return;
        }
        cols << RawColumn{d.label, d.key, readOnly};
    };
    if (id == u"players"_s || id == u"teams"_s) {
        for (const auto& dList = id == u"players"_s ? m_playerDefs : m_teamDefs; const FieldDef& d : dList)
            add(d, d.readOnly || d.kind == u"date"_s);
    } else if (id == u"teamPlayers"_s) {
        for (const char* key : {"id", "fullName"})
            if (const FieldDef* d = teamDef(QString::fromLatin1(key)))
                add(*d, true);
        cols << RawColumn{u"Team Player Amount"_s, u"#rosterCount"_s};
        for (int j = 0; j < rosterMax(); ++j)
            cols << RawColumn{u"Player %1"_s.arg(j + 1), u"#roster%1"_s.arg(j)};
    } else {
        return {};
    }
    QHash<QString, int> seen;
    for (RawColumn& c : cols)
        if (seen[c.name.toLower()]++ > 0)
            c.name += u" ("_s + c.key + u')';
    return cols;
}

QString R25SaveEditorManager::rawGet(const QString& kind, int index, const QString& key) const {
    const qsizetype at = kind == u"team"_s ? clubAt(index) : playerAt(index);
    if (at < 0)
        return {};
    if (key == u"#index"_s)
        return QString::number(index);
    if (key.startsWith(u"#roster"_s)) {
        const Ref club{at, m_clubArray.type, 0, 1, 0};
        const Ref count = resolve(club, clubPrefix() + u"m_rosterCount"_s);
        const Ref ids = resolve(club, clubPrefix() + u"@d72f45a8"_s);
        if (!count.ok() || !ids.ok())
            return {};
        if (key == u"#rosterCount"_s)
            return QString::number(readInt(count.at, 2));
        const int j = QStringView(key).mid(7).toInt();
        return j < ids.count ? QString::number(readInt(ids.at + 4 * j, 4)) : QString();
    }
    const qsizetype bar = key.indexOf(u'|');
    const FieldDef* d = kind == u"team"_s ? teamDef(bar < 0 ? key : key.left(bar)) : playerDef(bar < 0 ? key : key.left(bar));
    if (!d)
        return {};
    if (bar >= 0) {
        const int part = QStringLiteral("rgb").indexOf(key.back());
        return QString::number(quint8(m_data.at(at + d->rel + qMax(0, part))));
    }
    const QVariant v = fieldValue(at, *d);
    if (d->kind == u"bool"_s)
        return RawTableModel::boolText(v.toBool());
    if (d->kind == u"float"_s)
        return QString::number(v.toDouble(), 'g', 7);
    if (d->kind == u"text"_s || d->kind == u"colour"_s)
        return v.toString();
    return QString::number(static_cast<qint64>(v.toDouble()));
}

bool R25SaveEditorManager::rawSet(const QString& kind, int index, const QString& key, const QString& text, QString* error) {
    const qsizetype at = kind == u"team"_s ? clubAt(index) : playerAt(index);
    if (at < 0)
        return false;
    bool ok = false;
    qint64 v = 0;
    const auto number = [&](qint64 lo, qint64 hi) {
        v = RawTableModel::parseInt(text, &ok);
        if (!ok) {
            *error = u"\"%1\" isn't a number"_s.arg(text);
            return false;
        }
        if (v < lo || v > hi) {
            *error = u"%1 is out of range (%2 to %3)"_s.arg(v).arg(lo).arg(hi);
            return false;
        }
        return true;
    };
    if (key.startsWith(u"#roster"_s)) {
        const Ref club{at, m_clubArray.type, 0, 1, 0};
        const Ref count = resolve(club, clubPrefix() + u"m_rosterCount"_s);
        const Ref ids = resolve(club, clubPrefix() + u"@d72f45a8"_s);
        if (!count.ok() || !ids.ok())
            return false;
        if (key == u"#rosterCount"_s) {
            if (!number(0, qMin(rosterMax(), ids.count)))
                return false;
            writeInt(count.at, 2, v);
        } else {
            const int j = QStringView(key).mid(7).toInt();
            if (j >= ids.count || !number(0, 0xFFFFFFFFLL))
                return false;
            writeInt(ids.at + 4 * j, 4, v);
        }
        edited();
        return true;
    }
    const qsizetype bar = key.indexOf(u'|');
    const QString name = bar < 0 ? key : key.left(bar);
    const FieldDef* d = kind == u"team"_s ? teamDef(name) : playerDef(name);
    if (!d || d->readOnly)
        return false;
    if (bar >= 0) {
        if (!number(0, 255))
            return false;
        const int part = QStringLiteral("rgb").indexOf(key.back());
        uint rgb = QStringView(fieldValue(at, *d).toString()).mid(1).toUInt(nullptr, 16);
        const int shift = part == 0 ? 16 : part == 1 ? 8 : 0;
        rgb = (rgb & ~(0xFFu << shift)) | (uint(v) << shift);
        return setField(kind, index, name, u"#%1"_s.arg(rgb, 6, 16, QChar(u'0')));
    }
    if (d->kind == u"text"_s)
        return setField(kind, index, name, text);
    if (d->kind == u"bool"_s) {
        const bool on = RawTableModel::parseBool(text, &ok);
        if (!ok) {
            *error = u"\"%1\" isn't True or False"_s.arg(text);
            return false;
        }
        return setField(kind, index, name, on);
    }
    if (d->kind == u"float"_s) {
        const double f = text.trimmed().toDouble(&ok);
        if (!ok) {
            *error = u"\"%1\" isn't a number"_s.arg(text);
            return false;
        }
        return setField(kind, index, name, f);
    }
    const int bytes = qMin(d->size, 8);
    const bool isSigned = builtinSigned(d->elemKind);
    const qint64 lo = d->max > d->min ? d->min : isSigned ? -(qint64(1) << (8 * bytes - 1)) : 0;
    const qint64 hi = d->max > d->min ? d->max : bytes >= 8 ? INT64_MAX
                                               : isSigned ? (qint64(1) << (8 * bytes - 1)) - 1 : (qint64(1) << (8 * bytes)) - 1;
    if (!number(lo, hi))
        return false;
    return setField(kind, index, name, v);
}

bool R25SaveEditorManager::fillRawTable(const QString& id, RawTableModel* model) const {
    if (!model || !m_loaded)
        return false;
    const QList<RawColumn> cols = rawColumnsFor(id);
    if (cols.isEmpty())
        return false;
    const QString kind = id == u"players"_s ? u"player"_s : u"team"_s;
    const int count = kind == u"team"_s ? teamCount() : playerCount();
    QList<QStringList> rows;
    rows.reserve(count);
    for (int i = 0; i < count; ++i) {
        QStringList row;
        for (const RawColumn& c : std::as_const(cols))
            row << rawGet(kind, i, c.key);
        rows << row;
    }
    QString title;
    for (const auto& tList = rawTables(); const QVariant& t : tList)
        if (t.toMap().value(u"id"_s).toString() == id)
            title = t.toMap().value(u"title"_s).toString();
    model->setTable(id, title, cols, rows);
    return true;
}

QString R25SaveEditorManager::applyRawTable(RawTableModel* model) {
    if (!model || !m_loaded)
        return u"Nothing is loaded."_s;
    const QString id = model->tableId();
    const QString kind = id == u"players"_s ? u"player"_s : u"team"_s;
    const int count = kind == u"team"_s ? teamCount() : playerCount();
    int changed = 0;
    m_rawBatch = true;   // One refresh at the end, not one per cell.
    m_rawEdited = false;
    QString errors = model->apply(
        [model, count](int r) { return model->recordOfRow(r, count); },
        [this, &kind](int rec, const QString& key) { return rawGet(kind, rec, key); },
        [this, &kind](int rec, const QString& key, const QString& text, QString* error) {
            return rawSet(kind, rec, key, text, error);
        },
        &changed);
    m_rawBatch = false;
    if (m_rawEdited)
        edited();
    fillRawTable(id, model);
    if (!errors.isEmpty())
        return errors;
    setStatus(true, changed > 0 ? u"Saved %1 changes from %2."_s.arg(changed).arg(model->title())
                                : u"Nothing changed in %1."_s.arg(model->title()));
    return {};
}

int R25SaveEditorManager::repairRawIds(RawTableModel*) const { return 0; }
