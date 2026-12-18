#ifndef FLAT_LUA_DATA_H
#define FLAT_LUA_DATA_H

#include <functional>
#include <string>

/// The scripts' flat Lua data (Rugby League 26, Rugby 25, AFL 23, Cricket 24, Tiebreak, and the older Rugby League
/// Live 3, Rugby League Live 4 and Don Bradman Cricket 17): the script-config tables, built into data the game reads
/// without running Lua ("CFlatLuaTable"). The format is the same in all of them (the PC versions are little endian).
/// Three files, hashed as "flatluadata" / "flatluadata.init" / "flatluadata.init.debug" of type "blob":
///
///   flatluadata.blob.dat                  the tables
///   flatluadata.init.blob.luadata         what's worked out when the game starts (native enums, other modules' values,
///                                         vectors made from expressions) and where it goes
///   flatluadata.init.debug.blob.luadata   for each of those, the script and key it came from (error messages)
///
/// flatluadata.blob.dat (little endian):
///   u32 magic 0xF7A1DA1A, u32 object count, u32 string index offset, u32 object offsets[count]
///   objects, object 0 the root table (module name -> the module's table):
///     table:  u32 (array count << 17) | (hash count << 2), array values, then {key, value} pairs sorted by key
///     vector: two to four floats, the first one's low 2 bits the type: 01 native.vec2 / vec3 / vec4 (by size),
///             11 native.CRange(min, max)
///   string index: u32 count << 2, {u32 MurmurHash2 (seed 0xDEADBEEF) of the string, u32 string value} sorted by
///   hash; then the strings (null terminated)
///   values (32 bits): low bit 1 a float (its low bit lost to the tag), low 2 bits 10 an integer (value >> 2,
///   30 bits signed), low 3 bits 100 a reference (value >> 3: an object below the object count, else the string at
///   that file offset), 0xC0000000 true, 0x40000000 false, 0 filled in at start up.
/// flatluadata.init.blob.luadata: u32 import count, {name, module} string offsets ("FLATLUADATA_IMPORT_x" = another
///   module), u32 count, {expression, u32 slot count, u32 slots (offsets in the blob)}, u32 count, {expression,
///   u32 0x14, u32 object offset} (native.vec2 objects made from expressions), u32 count, u32 table offsets (tables
///   whose keys are filled in, sorted again by the game), then the strings.
/// flatluadata.init.debug.blob.luadata: {u32 script path, u32 key path} per expression and object of the init file,
///   then the strings.
///
/// decompile() writes the tables as Lua source:
///     local FLATLUADATA_IMPORT_x = import("x")      -- the init file's imports
///     return { ["script-config.design.stamina_config"] = { VibrationCoolDown = 1.6, ... }, ... }
/// with the values worked out at start up as the expressions the game evaluates ([native.EGait.Idle] = 0.00333).
/// compile() reads that back: literals and tables go into the blob; any other expression into the init file.
/// Plain C++ (no Qt), so it can be tested on its own; FlatLuaManager does the rest.
namespace FlatLuaData {

constexpr unsigned kMagic = 0xF7A1DA1Au;
/// The V4 games' script paths in the debug file ("src/script-game/script-config/design/x.lua"); the older games use
/// their own folder ("rll4/script-config/...").
inline const char* const kDefaultScriptRoot = "src/script-game/";

/// The script root a game's flatluadata.init.debug.blob.luadata uses (kDefaultScriptRoot when it has none).
std::string scriptRootOf(const std::string& debug);

bool isBlob(const std::string& data);

/// False with `error` when the files aren't flat Lua data.
bool decompile(const std::string& blob, const std::string& init, std::string& source, std::string& error);

struct Compiled {
    std::string blob, init, debug;
};
/// Checks one expression the game will evaluate at start up (everything that isn't a literal, a table or a vector of
/// numbers): false with why when it isn't valid Lua. FlatLuaManager compiles "return <expression>" with LuaJIT, so a
/// typo is found here instead of when the game starts.
using ExpressionCheck = std::function<bool(const std::string& expression, std::string& why)>;

/// False with `error` and the 1 based source `line` it's on.
/// `scriptRoot`: the debug file's script folder (scriptRootOf() the game's own debug file).
bool compile(const std::string& source, Compiled& out, std::string& error, int& line,
             const ExpressionCheck& check = nullptr, const std::string& scriptRoot = kDefaultScriptRoot);

} // namespace FlatLuaData

#endif // FLAT_LUA_DATA_H
