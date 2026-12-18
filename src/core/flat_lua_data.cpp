#include "flat_lua_data.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace FlatLuaData {

namespace {

constexpr uint32_t kTrue = 0xC0000000u;
constexpr uint32_t kFalse = 0x40000000u;
constexpr uint32_t kVec2ObjectCode = 0x14;   // The init file's code for a native.vec2 made from an expression.
constexpr int kMaxDepth = 200;

uint32_t murmur2(const std::string& data) {
    constexpr uint32_t m = 0x5BD1E995u;
    const auto* p = reinterpret_cast<const unsigned char*>(data.data());
    size_t len = data.size();
    uint32_t h = 0xDEADBEEFu ^ uint32_t(len);
    while (len >= 4) {
        uint32_t k = uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
        k *= m;
        k ^= k >> 24;
        k *= m;
        h *= m;
        h ^= k;
        p += 4;
        len -= 4;
    }
    switch (len) {
    case 3: h ^= uint32_t(p[2]) << 16; [[fallthrough]];
    case 2: h ^= uint32_t(p[1]) << 8; [[fallthrough]];
    case 1: h ^= p[0]; h *= m;
    }
    h ^= h >> 13;
    h *= m;
    h ^= h >> 15;
    return h;
}

float toFloat(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}
uint32_t toBits(float f) {
    uint32_t bits;
    std::memcpy(&bits, &f, 4);
    return bits;
}

bool isKeyword(const std::string& s) {
    static const std::set<std::string> words = {"and", "break", "do", "else", "elseif", "end", "false", "for",
                                                "function", "goto", "if", "in", "local", "nil", "not", "or",
                                                "repeat", "return", "then", "true", "until", "while"};
    return words.count(s) > 0;
}
bool isIdentStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
bool isIdentChar(char c) { return isIdentStart(c) || (c >= '0' && c <= '9'); }
bool isIdentifier(const std::string& s) {
    if (s.empty() || !isIdentStart(s[0]))
        return false;
    for (char c : s)
        if (!isIdentChar(c))
            return false;
    return !isKeyword(s);
}

// The shortest decimal text of one of the candidate bit patterns (the tags take a float's lowest bits, so any of
// them is the value): "0.1", not "0.100000001".
std::string shortFloat(const std::vector<uint32_t>& candidates) {
    std::string best;
    for (uint32_t bits : candidates) {
        const float f = toFloat(bits);
        std::string s;
        if (std::isnan(f))
            s = "(0/0)";
        else if (std::isinf(f))
            s = f > 0 ? "math.huge" : "-math.huge";
        else {
            char buf[64];
            for (int p = 1; p <= 9; ++p) {
                std::snprintf(buf, sizeof buf, "%.*g", p, double(f));
                if (toBits(std::strtof(buf, nullptr)) == bits)
                    break;
            }
            s = buf;
            if (s.find_first_of(".eEn") == std::string::npos)
                s += ".0";   // A float stays a float when compiled (whole numbers are integers).
        }
        if (best.empty() || s.size() < best.size())
            best = s;
    }
    return best;
}

std::string luaString(const std::string& bytes) {
    std::string out = "\"";
    for (const unsigned char c : bytes) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '"': out += "\\\""; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20 || c > 0x7E)
                out += "\\" + std::to_string(int(c));
            else
                out += char(c);
        }
    }
    return out + "\"";
}

// ================================================================================================================
// Reading
// ================================================================================================================

struct Reader {
    const std::string& d;
    const std::string& init;
    uint32_t count = 0, stringIndex = 0;
    std::vector<uint32_t> offsets, ends;
    std::vector<std::pair<std::string, std::string>> imports;
    std::unordered_map<uint32_t, std::string> slotExpr;     // Blob offset -> expression.
    std::unordered_map<uint32_t, std::string> objectExpr;   // Object offset -> expression.
    std::vector<char> visiting;

    Reader(const std::string& blob, const std::string& initData) : d(blob), init(initData) {}

    static uint32_t u32(const std::string& b, size_t at) {
        if (at + 4 > b.size())
            throw std::runtime_error("The file ends too early.");
        const auto* p = reinterpret_cast<const unsigned char*>(b.data() + at);
        return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
    }
    static std::string cString(const std::string& b, size_t at) {
        if (at >= b.size())
            throw std::runtime_error("A string is out of the file.");
        const size_t end = b.find('\0', at);
        if (end == std::string::npos)
            throw std::runtime_error("A string isn't terminated.");
        return b.substr(at, end - at);
    }

    void read() {
        if (u32(d, 0) != kMagic) {
            if (d.size() >= 4 && u32(d, 0) == 0x1ADAA1F7u)
                throw std::runtime_error("This is a console version's flat Lua data (big endian): only the PC "
                                         "versions' can be opened.");
            throw std::runtime_error("This isn't flatluadata.blob.dat (no 0xF7A1DA1A magic).");
        }
        count = u32(d, 4);
        stringIndex = u32(d, 8);
        if (count == 0 || 12 + uint64_t(count) * 4 > d.size() || stringIndex > d.size())
            throw std::runtime_error("The blob's header is broken.");
        for (uint32_t i = 0; i < count; ++i)
            offsets.push_back(u32(d, 12 + size_t(i) * 4));
        for (uint32_t i = 0; i < count; ++i) {
            ends.push_back(i + 1 < count ? offsets[i + 1] : stringIndex);
            if (offsets[i] > ends[i] || ends[i] > d.size())
                throw std::runtime_error("The blob's object table is broken.");
        }
        visiting.assign(count, 0);

        if (init.empty())
            return;
        size_t p = 0;
        const uint32_t importCount = u32(init, p);
        p += 4;
        for (uint32_t i = 0; i < importCount; ++i, p += 8)
            imports.emplace_back(cString(init, u32(init, p)), cString(init, u32(init, p + 4)));
        const uint32_t records = u32(init, p);
        p += 4;
        for (uint32_t i = 0; i < records; ++i) {
            const std::string expr = cString(init, u32(init, p));
            const uint32_t slots = u32(init, p + 4);
            p += 8;
            for (uint32_t k = 0; k < slots; ++k, p += 4)
                slotExpr[u32(init, p)] = expr;
        }
        const uint32_t objects = u32(init, p);
        p += 4;
        for (uint32_t i = 0; i < objects; ++i, p += 12)
            objectExpr[u32(init, p + 8)] = cString(init, u32(init, p));
    }

    std::string string(uint32_t at) const { return cString(d, at); }

    std::string value(uint32_t v, uint32_t slot, int depth) {
        if (const auto it = slotExpr.find(slot); it != slotExpr.end())
            return it->second;
        if (v == kTrue)
            return "true";
        if (v == kFalse)
            return "false";
        if (v & 1)
            return shortFloat({v & ~1u, v | 1u});
        if ((v & 3) == 2)
            return std::to_string(int32_t(v) >> 2);
        if ((v & 7) == 4) {
            const uint32_t ref = v >> 3;
            if (ref < count)
                return object(ref, depth);
            return luaString(string(ref));
        }
        if (v == 0)
            return "nil";
        char buf[64];
        std::snprintf(buf, sizeof buf, "Unknown value 0x%08X at 0x%X.", v, slot);
        throw std::runtime_error(buf);
    }

    std::string key(uint32_t k, uint32_t slot, int depth) {
        if (const auto it = slotExpr.find(slot); it != slotExpr.end())
            return "[" + it->second + "]";
        if ((k & 7) == 4 && (k >> 3) >= count) {
            const std::string name = string(k >> 3);
            return isIdentifier(name) ? name : "[" + luaString(name) + "]";
        }
        return "[" + value(k, slot, depth) + "]";
    }

    std::string object(uint32_t t, int depth) {
        if (depth > kMaxDepth || visiting[t])
            throw std::runtime_error("The tables refer to each other in a loop.");
        const uint32_t a = offsets[t], b = ends[t];
        if (const auto it = objectExpr.find(a); it != objectExpr.end())
            return it->second;
        const uint32_t header = u32(d, a);
        if (header & 3) {   // A vector / range.
            const uint32_t n = (b - a) / 4;
            if (n < 2 || n > 4)
                throw std::runtime_error("A vector has " + std::to_string(n) + " values.");
            std::vector<uint32_t> first;
            for (uint32_t tag = 0; tag < 4; ++tag)
                first.push_back((header & ~3u) | tag);
            std::string out = (header & 3) == 3 ? "native.CRange(" : "native.vec" + std::to_string(n) + "(";
            out += shortFloat(first);
            for (uint32_t i = 1; i < n; ++i)
                out += ", " + shortFloat({u32(d, a + 4 * i)});
            return out + ")";
        }
        const uint32_t arrayCount = header >> 17, hashCount = (header >> 2) & 0x7FFF;
        if (4 + uint64_t(arrayCount) * 4 + uint64_t(hashCount) * 8 > b - a)
            throw std::runtime_error("A table is bigger than its space.");
        visiting[t] = 1;
        const std::string indent(size_t(depth) + 1, '\t');
        std::vector<std::string> items;
        uint32_t p = a + 4;
        for (uint32_t i = 0; i < arrayCount; ++i, p += 4)
            items.push_back(indent + value(u32(d, p), p, depth + 1));
        for (uint32_t i = 0; i < hashCount; ++i, p += 8)
            items.push_back(indent + key(u32(d, p), p, depth + 1) + " = " + value(u32(d, p + 4), p + 4, depth + 1));
        visiting[t] = 0;
        if (items.empty())
            return "{}";
        std::string out = "{\n";
        for (size_t i = 0; i < items.size(); ++i)
            out += items[i] + (i + 1 < items.size() ? ",\n" : "\n");
        return out + std::string(size_t(depth), '\t') + "}";
    }
};

// ================================================================================================================
// Parsing
// ================================================================================================================

// `at`: the byte in the source it's about (made a line number by compile()).
struct SyntaxError : std::runtime_error {
    size_t at;
    SyntaxError(const std::string& message, size_t position) : std::runtime_error(message), at(position) {}
};

struct Node {
    enum Kind { Num, Str, Bool, Nil, Vec, Expr, Table } kind = Nil;
    std::string text;               // Num / Expr: as written; Str: the bytes; Vec: "vec2" ... "CRange".
    bool boolean = false;
    std::vector<double> numbers;    // Vec.
    std::vector<Node> array;        // Table: the positional values,
    std::vector<Node> keys;         // and the keyed ones.
    std::vector<Node> values;
    size_t at = 0;                  // Where it starts in the source (for errors).
};

class Parser {
public:
    explicit Parser(const std::string& text) : t(text) {}

    std::vector<std::pair<std::string, std::string>> imports;

    Node document() {
        for (;;) {
            ws();
            const size_t save = p;
            if (!word("local"))
                break;
            ws();
            const std::string name = identifier();
            ws();
            if (name.empty() || !take('=')) {
                p = save;
                break;
            }
            ws();
            if (!word("import")) {
                p = save;
                break;
            }
            ws();
            expect('(');
            ws();
            const std::string module = quoted();
            ws();
            expect(')');
            imports.emplace_back(name, module);
        }
        ws();
        if (!word("return"))
            fail("'return { ... }' expected (the tables after the import lines)");
        ws();
        if (!peek('{'))
            fail("'{' expected after return");
        Node root = table();
        ws();
        if (p != t.size())
            fail("text after the tables' closing '}'");
        return root;
    }

    // Number literals as written ("-0.5", "1e-3", "0x10"), plus math.huge.
    static bool isNumber(const std::string& s) {
        if (s == "math.huge" || s == "-math.huge" || s == "(0/0)")
            return true;
        size_t i = 0;
        if (i < s.size() && s[i] == '-')
            ++i;
        if (i + 1 < s.size() && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
            i += 2;
            const size_t start = i;
            while (i < s.size() && std::isxdigit(static_cast<unsigned char>(s[i])))
                ++i;
            return i > start && i == s.size();
        }
        size_t digits = 0;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])))
            ++i, ++digits;
        if (i < s.size() && s[i] == '.') {
            ++i;
            while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])))
                ++i, ++digits;
        }
        if (digits == 0)
            return false;
        if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
            ++i;
            if (i < s.size() && (s[i] == '+' || s[i] == '-'))
                ++i;
            const size_t start = i;
            while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])))
                ++i;
            if (i == start)
                return false;
        }
        return i == s.size();
    }

private:
    const std::string& t;
    size_t p = 0;

    [[noreturn]] void fail(const std::string& message, size_t at = std::string::npos) const {
        throw SyntaxError(message, at == std::string::npos ? p : at);
    }

    bool peek(char c) const { return p < t.size() && t[p] == c; }
    bool take(char c) {
        if (!peek(c))
            return false;
        ++p;
        return true;
    }
    void expect(char c) {
        ws();
        if (!take(c))
            fail(std::string("'") + c + "' expected");
    }
    bool word(const char* w) {
        const size_t n = std::strlen(w);
        if (t.compare(p, n, w) != 0 || (p + n < t.size() && isIdentChar(t[p + n])))
            return false;
        p += n;
        return true;
    }
    std::string identifier() {
        if (p >= t.size() || !isIdentStart(t[p]))
            return {};
        const size_t start = p;
        while (p < t.size() && isIdentChar(t[p]))
            ++p;
        return t.substr(start, p - start);
    }
    // "[[" / "[==[": the level, else -1.
    int longBracket(size_t at) const {
        if (at >= t.size() || t[at] != '[')
            return -1;
        size_t i = at + 1;
        int level = 0;
        while (i < t.size() && t[i] == '=')
            ++i, ++level;
        return i < t.size() && t[i] == '[' ? level : -1;
    }

    void ws() {
        while (p < t.size()) {
            const unsigned char c = static_cast<unsigned char>(t[p]);
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                ++p;
            } else if (c == 0xEF && t.compare(p, 3, "\xEF\xBB\xBF") == 0) {
                p += 3;   // UTF-8 byte order mark.
            } else if (t.compare(p, 2, "--") == 0) {
                const int level = longBracket(p + 2);
                if (level >= 0) {
                    const std::string close = "]" + std::string(size_t(level), '=') + "]";
                    const size_t end = t.find(close, p);
                    p = end == std::string::npos ? t.size() : end + close.size();
                } else {
                    const size_t end = t.find('\n', p);
                    p = end == std::string::npos ? t.size() : end + 1;
                }
            } else {
                break;
            }
        }
    }

    // A string literal at p: its bytes (escapes worked out).
    std::string quoted() {
        const size_t start = p;
        const int level = longBracket(p);
        if (level >= 0) {
            const std::string close = "]" + std::string(size_t(level), '=') + "]";
            const size_t bodyStart = p + size_t(level) + 2;
            const size_t end = t.find(close, bodyStart);
            if (end == std::string::npos)
                fail("unfinished long string", start);
            std::string body = t.substr(bodyStart, end - bodyStart);
            if (!body.empty() && body[0] == '\n')
                body.erase(0, 1);
            p = end + close.size();
            return body;
        }
        if (p >= t.size() || (t[p] != '"' && t[p] != '\''))
            fail("a string expected");
        const char q = t[p++];
        std::string out;
        for (;;) {
            if (p >= t.size() || t[p] == '\n')
                fail("unfinished string", start);
            const char c = t[p];
            if (c == q) {
                ++p;
                return out;
            }
            if (c != '\\') {
                out += c;
                ++p;
                continue;
            }
            ++p;
            if (p >= t.size())
                fail("unfinished string", start);
            const char e = t[p];
            switch (e) {
            case 'n': out += '\n'; ++p; break;
            case 't': out += '\t'; ++p; break;
            case 'r': out += '\r'; ++p; break;
            case 'a': out += '\a'; ++p; break;
            case 'b': out += '\b'; ++p; break;
            case 'f': out += '\f'; ++p; break;
            case 'v': out += '\v'; ++p; break;
            case '\\': case '"': case '\'': out += e; ++p; break;
            case '\n': out += '\n'; ++p; break;
            case 'x': {
                if (p + 2 >= t.size() || !std::isxdigit(static_cast<unsigned char>(t[p + 1]))
                    || !std::isxdigit(static_cast<unsigned char>(t[p + 2])))
                    fail("bad \\x escape");
                out += char(std::strtol(t.substr(p + 1, 2).c_str(), nullptr, 16));
                p += 3;
                break;
            }
            default:
                if (std::isdigit(static_cast<unsigned char>(e))) {
                    int value = 0, n = 0;
                    while (n < 3 && p < t.size() && std::isdigit(static_cast<unsigned char>(t[p])))
                        value = value * 10 + (t[p++] - '0'), ++n;
                    if (value > 255)
                        fail("escape over 255");
                    out += char(value);
                } else {
                    fail(std::string("bad escape '\\") + e + "'");
                }
            }
        }
    }

    // The text of an expression up to a top level separator (',' ';' '}', or ']' in a key), strings and brackets
    // skipped.
    std::string rawExpression(bool key) {
        ws();
        const size_t start = p;
        int depth = 0;
        while (p < t.size()) {
            const char c = t[p];
            if (c == '"' || c == '\'' || longBracket(p) >= 0) {
                quoted();
                continue;
            }
            if (t.compare(p, 2, "--") == 0)
                fail("a comment inside a value");
            if (c == '(' || c == '[' || c == '{') {
                ++depth;
            } else if (c == ')' || c == ']' || c == '}') {
                if (depth == 0 && (c == '}' || (key && c == ']')))
                    break;
                if (--depth < 0)
                    fail(std::string("unbalanced '") + c + "'");
            } else if (depth == 0 && (c == ',' || c == ';')) {
                break;
            }
            ++p;
        }
        size_t end = p;
        while (end > start && std::isspace(static_cast<unsigned char>(t[end - 1])))
            --end;
        if (end == start)
            fail("a value expected");
        return t.substr(start, end - start);
    }

    Node classify(const std::string& text, size_t at) {
        Node n;
        n.at = at;
        if (isNumber(text)) {
            n.kind = Node::Num;
            n.text = text;
            return n;
        }
        if (text == "true" || text == "false") {
            n.kind = Node::Bool;
            n.boolean = text == "true";
            return n;
        }
        if (text == "nil") {
            n.kind = Node::Nil;
            return n;
        }
        if (text[0] == '"' || text[0] == '\'' || longBracket(at) >= 0) {
            Parser sub(text);
            const std::string bytes = sub.quoted();
            if (sub.p == text.size()) {
                n.kind = Node::Str;
                n.text = bytes;
                return n;
            }
        }
        // native.vec2 / vec3 / vec4 / CRange of numbers.
        for (const char* name : {"vec2", "vec3", "vec4", "CRange"}) {
            const std::string prefix = std::string("native.") + name;
            if (text.compare(0, prefix.size(), prefix) != 0)
                continue;
            size_t i = prefix.size();
            while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i])))
                ++i;
            if (i >= text.size() || text[i] != '(' || text.back() != ')')
                continue;
            const std::string inner = text.substr(i + 1, text.size() - i - 2);
            std::vector<std::string> parts;
            size_t from = 0;
            for (;;) {
                const size_t comma = inner.find(',', from);
                std::string part = inner.substr(from, comma == std::string::npos ? std::string::npos : comma - from);
                const size_t b = part.find_first_not_of(" \t\r\n"), e = part.find_last_not_of(" \t\r\n");
                parts.push_back(b == std::string::npos ? std::string() : part.substr(b, e - b + 1));
                if (comma == std::string::npos)
                    break;
                from = comma + 1;
            }
            if (!std::all_of(parts.begin(), parts.end(), [](const std::string& s) { return isNumber(s); }))
                break;   // Made from other values: worked out at start up.
            const size_t want = name[0] == 'C' ? 2 : size_t(name[3] - '0');
            if (parts.size() != want)
                fail(prefix + " takes " + std::to_string(want) + " numbers", at);
            n.kind = Node::Vec;
            n.text = name;
            for (const std::string& s : parts)
                n.numbers.push_back(numberValue(s));
            return n;
        }
        n.kind = Node::Expr;
        n.text = text;
        return n;
    }

public:
    static double numberValue(const std::string& s) {
        if (s == "math.huge")
            return HUGE_VAL;
        if (s == "-math.huge")
            return -HUGE_VAL;
        if (s == "(0/0)")
            return std::nan("");
        const bool negative = !s.empty() && s[0] == '-';
        const std::string body = negative ? s.substr(1) : s;
        double v;
        if (body.size() > 2 && body[0] == '0' && (body[1] == 'x' || body[1] == 'X'))
            v = double(std::strtoull(body.c_str() + 2, nullptr, 16));
        else
            v = std::strtod(body.c_str(), nullptr);
        return negative ? -v : v;
    }

private:
    Node value() {
        ws();
        const size_t at = p;
        if (peek('{'))
            return table();
        return classify(rawExpression(false), at);
    }

    Node table() {
        Node node;
        node.kind = Node::Table;
        node.at = p;
        expect('{');
        for (;;) {
            ws();
            if (take('}'))
                return node;
            const size_t at = p;
            if (peek('[') && longBracket(p) < 0) {
                ++p;
                Node k = classify(rawExpression(true), at);
                expect(']');
                expect('=');
                node.keys.push_back(std::move(k));
                node.values.push_back(value());
            } else {
                const size_t save = p;
                const std::string name = identifier();
                ws();
                if (!name.empty() && !isKeyword(name) && peek('=') && !(p + 1 < t.size() && t[p + 1] == '=')) {
                    ++p;
                    Node k;
                    k.kind = Node::Str;
                    k.text = name;
                    k.at = at;
                    node.keys.push_back(std::move(k));
                    node.values.push_back(value());
                } else {
                    p = save;
                    node.array.push_back(value());
                }
            }
            ws();
            if (!take(',') && !take(';') && !peek('}'))
                fail("',' or '}' expected");
        }
    }
};

// ================================================================================================================
// Writing
// ================================================================================================================

void put32(std::string& out, size_t at, uint32_t v) {
    out[at] = char(v);
    out[at + 1] = char(v >> 8);
    out[at + 2] = char(v >> 16);
    out[at + 3] = char(v >> 24);
}

// A list of u32 words, some of them string offsets, then the strings (each once): the init and debug files.
struct PackedWords {
    std::vector<uint32_t> words;
    std::vector<std::pair<size_t, std::string>> strings;   // Word index -> string.
    void number(uint32_t v) { words.push_back(v); }
    void text(const std::string& s) {
        strings.emplace_back(words.size(), s);
        words.push_back(0);
    }
    std::string bytes() const {
        std::map<std::string, uint32_t> pool;
        std::vector<const std::string*> order;
        uint32_t at = uint32_t(words.size() * 4);
        for (const auto& [index, s] : strings)
            if (pool.emplace(s, at).second) {
                order.push_back(&pool.find(s)->first);
                at += uint32_t(s.size() + 1);
            }
        std::string out(at, '\0');
        std::vector<uint32_t> w = words;
        for (const auto& [index, s] : strings)
            w[index] = pool.at(s);
        for (size_t i = 0; i < w.size(); ++i)
            put32(out, i * 4, w[i]);
        for (const std::string* s : order)
            std::memcpy(&out[pool.at(*s)], s->data(), s->size());
        return out;
    }
};

uint32_t numberBits(const Node& n) {
    const double v = Parser::numberValue(n.text);
    const bool hex = n.text.find_first_of("xX") != std::string::npos;
    const bool integerText = hex || n.text.find_first_of(".eE") == std::string::npos;
    if (integerText && std::isfinite(v) && v == std::floor(v) && v >= -536870912.0 && v < 536870912.0)
        return (uint32_t(int32_t(v)) << 2) | 2u;
    return toBits(float(v)) | 1u;
}

class Writer {
public:
    std::string blob, init, debug;
    std::string scriptRoot = kDefaultScriptRoot;   // The debug file's script paths: <root>script-config/....lua

    void write(const std::vector<std::pair<std::string, std::string>>& imports, const Node& root) {
        objects.emplace_back();
        queue.push_back({0, &root, std::string(), std::string(), false});
        while (!queue.empty()) {
            const Pending job = queue.front();
            queue.pop_front();
            build(job);
        }
        layout();
        pack(imports);
    }

private:
    struct Object {
        std::vector<uint32_t> words;
        bool table = false;
        uint32_t arrayCount = 0, hashCount = 0;
    };
    struct Pending {
        size_t object;
        const Node* node;
        std::string module, path;
        bool vecExpression;
    };
    struct Fixup {
        size_t object, word;
        bool isString;
        size_t target;            // Object index, or string index.
    };
    struct Record {
        std::string expression;
        std::vector<std::pair<size_t, size_t>> slots;   // (object, word)
        std::string module, path;
    };
    struct ObjectRecord {
        std::string expression;
        size_t object;
        std::string module, path;
    };

    std::vector<Object> objects;
    std::deque<Pending> queue;
    std::vector<Fixup> fixups;
    std::vector<std::string> strings;
    std::unordered_map<std::string, size_t> stringIndex;
    std::vector<Record> records;
    std::unordered_map<std::string, size_t> recordIndex;
    std::vector<ObjectRecord> objectRecords;
    std::vector<size_t> resort;
    std::vector<uint32_t> offsets;
    std::vector<uint32_t> stringOffsets;

    size_t internString(const std::string& s) {
        const auto it = stringIndex.find(s);
        if (it != stringIndex.end())
            return it->second;
        strings.push_back(s);
        stringIndex.emplace(s, strings.size() - 1);
        return strings.size() - 1;
    }
    void addExpression(const std::string& e, size_t object, size_t word, const std::string& module,
                       const std::string& path) {
        auto it = recordIndex.find(e);
        if (it == recordIndex.end()) {
            records.push_back({e, {}, module, path});
            it = recordIndex.emplace(e, records.size() - 1).first;
        }
        records[it->second].slots.emplace_back(object, word);
    }
    size_t newObject(const Node* node, const std::string& module, const std::string& path, bool vecExpression) {
        objects.emplace_back();
        queue.push_back({objects.size() - 1, node, module, path, vecExpression});
        return objects.size() - 1;
    }

    // A value's word (0 when it's filled in later: a reference, or an expression worked out at start up).
    uint32_t encode(const Node& n, size_t object, size_t word, const std::string& module, const std::string& path,
                    bool isKey) {
        switch (n.kind) {
        case Node::Num:
            return numberBits(n);
        case Node::Bool:
            return n.boolean ? kTrue : kFalse;
        case Node::Nil:
            return 0;
        case Node::Str:
            fixups.push_back({object, word, true, internString(n.text)});
            return 0;
        case Node::Expr:
            // A native.vec2 made from other values is an object the game fills in (the init file's objects).
            if (!isKey && n.text.compare(0, 12, "native.vec2(") == 0) {
                fixups.push_back({object, word, false, newObject(&n, module, path, true)});
                return 0;
            }
            addExpression(n.text, object, word, module, path);
            return 0;
        case Node::Vec:
        case Node::Table:
            fixups.push_back({object, word, false, newObject(&n, module, path, false)});
            return 0;
        }
        return 0;
    }

    static std::string keyPath(const std::string& path, const Node& key) {
        if (key.kind == Node::Str)
            return isIdentifier(key.text) ? (path.empty() ? key.text : path + "." + key.text)
                                          : path + "[" + luaString(key.text) + "]";
        return path + "[" + (key.kind == Node::Expr || key.kind == Node::Num ? key.text : std::string("?")) + "]";
    }

    void build(const Pending& job) {
        Object& o = objects[job.object];
        const Node& n = *job.node;
        if (job.vecExpression) {
            o.words = {0, 0};
            objectRecords.push_back({n.text, job.object, job.module, job.path});
            return;
        }
        if (n.kind == Node::Vec) {
            for (double v : n.numbers)
                o.words.push_back(toBits(float(v)));
            o.words[0] = (o.words[0] & ~3u) | (n.text == "CRange" ? 3u : 1u);
            return;
        }
        // A table: header, array values, {key, value} pairs.
        std::vector<uint32_t> words(1, 0);
        const size_t object = job.object;
        for (size_t i = 0; i < n.array.size(); ++i) {
            words.push_back(0);
            const std::string path = job.path + "[" + std::to_string(i + 1) + "]";
            words.back() = encode(n.array[i], object, words.size() - 1, job.module, path, false);
        }
        const uint32_t arrayCount = uint32_t(n.array.size());
        uint32_t hashCount = 0;
        bool expressionKey = false;
        for (size_t i = 0; i < n.keys.size(); ++i) {
            const Node& k = n.keys[i];
            const Node& v = n.values[i];
            if (v.kind == Node::Nil)
                continue;
            if (k.kind == Node::Nil || k.kind == Node::Table || k.kind == Node::Vec)
                throw SyntaxError("a key can't be nil, a table or a vector", k.at);
            // The root's keys are the modules.
            const std::string module = job.object == 0 && k.kind == Node::Str ? k.text : job.module;
            const std::string path = job.object == 0 ? std::string() : keyPath(job.path, k);
            words.push_back(0);
            words.push_back(0);
            const size_t kw = words.size() - 2;
            if (k.kind == Node::Expr) {
                expressionKey = true;
                addExpression(k.text, object, kw, module, job.path);
            } else {
                words[kw] = encode(k, object, kw, module, path, true);
            }
            words[kw + 1] = encode(v, object, kw + 1, module, path, false);
            ++hashCount;
        }
        if (arrayCount >= (1u << 15) || hashCount >= (1u << 15))
            throw SyntaxError("a table has more than 32767 values", n.at);
        words[0] = (arrayCount << 17) | (hashCount << 2);
        if (expressionKey)
            resort.push_back(object);
        Object& target = objects[object];   // (objects may have grown)
        target.words = std::move(words);
        target.table = true;
        target.arrayCount = arrayCount;
        target.hashCount = hashCount;
    }

    void layout() {
        const size_t count = objects.size();
        uint32_t at = uint32_t(12 + count * 4);
        for (const Object& o : objects) {
            offsets.push_back(at);
            at += uint32_t(o.words.size() * 4);
        }
        const uint32_t indexOffset = at;
        at += uint32_t(4 + strings.size() * 8);
        for (const std::string& s : strings) {
            stringOffsets.push_back(at);
            at += uint32_t(s.size() + 1);
        }
        if (uint64_t(at) >= (1ull << 29))
            throw std::runtime_error("The tables are too big for the format.");

        for (const Fixup& f : fixups)
            objects[f.object].words[f.word] = f.isString ? (stringOffsets[f.target] << 3) | 4u
                                                         : (uint32_t(f.target) << 3) | 4u;
        // Each table's pairs sorted by their key (the game looks keys up by binary search); the expressions'
        // slots follow their pairs.
        std::unordered_map<size_t, std::vector<size_t>> moved;   // object -> old word -> new word
        for (size_t i = 0; i < count; ++i) {
            Object& o = objects[i];
            if (!o.table || o.hashCount < 2)
                continue;
            const size_t base = 1 + o.arrayCount;
            std::vector<size_t> order(o.hashCount);
            for (size_t j = 0; j < order.size(); ++j)
                order[j] = j;
            std::stable_sort(order.begin(), order.end(), [&](size_t x, size_t y) {
                return o.words[base + 2 * x] < o.words[base + 2 * y];
            });
            std::vector<uint32_t> old = o.words;
            std::vector<size_t>& map = moved[i];
            map.resize(o.words.size());
            for (size_t w = 0; w < map.size(); ++w)
                map[w] = w;
            for (size_t j = 0; j < order.size(); ++j) {
                o.words[base + 2 * j] = old[base + 2 * order[j]];
                o.words[base + 2 * j + 1] = old[base + 2 * order[j] + 1];
                map[base + 2 * order[j]] = base + 2 * j;
                map[base + 2 * order[j] + 1] = base + 2 * j + 1;
            }
        }
        for (Record& r : records)
            for (auto& [object, word] : r.slots)
                if (const auto it = moved.find(object); it != moved.end())
                    word = it->second[word];

        blob.assign(at, '\0');
        put32(blob, 0, kMagic);
        put32(blob, 4, uint32_t(count));
        put32(blob, 8, indexOffset);
        for (size_t i = 0; i < count; ++i) {
            put32(blob, 12 + i * 4, offsets[i]);
            for (size_t w = 0; w < objects[i].words.size(); ++w)
                put32(blob, offsets[i] + w * 4, objects[i].words[w]);
        }
        std::vector<std::pair<uint32_t, uint32_t>> index;
        for (size_t s = 0; s < strings.size(); ++s)
            index.emplace_back(murmur2(strings[s]), (stringOffsets[s] << 3) | 4u);
        std::sort(index.begin(), index.end());
        put32(blob, indexOffset, uint32_t(strings.size()) << 2);
        for (size_t j = 0; j < index.size(); ++j) {
            put32(blob, indexOffset + 4 + j * 8, index[j].first);
            put32(blob, indexOffset + 8 + j * 8, index[j].second);
        }
        for (size_t s = 0; s < strings.size(); ++s)
            std::memcpy(&blob[stringOffsets[s]], strings[s].data(), strings[s].size());
    }

    std::string scriptPath(const std::string& module) const {
        std::string path = module;
        std::replace(path.begin(), path.end(), '.', '/');
        return scriptRoot + path + ".lua";
    }

    void pack(const std::vector<std::pair<std::string, std::string>>& imports) {
        PackedWords w;
        w.number(uint32_t(imports.size()));
        for (const auto& [name, module] : imports) {
            w.text(name);
            w.text(module);
        }
        w.number(uint32_t(records.size()));
        for (const Record& r : records) {
            w.text(r.expression);
            w.number(uint32_t(r.slots.size()));
            for (const auto& [object, word] : r.slots)
                w.number(offsets[object] + uint32_t(word * 4));
        }
        w.number(uint32_t(objectRecords.size()));
        for (const ObjectRecord& r : objectRecords) {
            w.text(r.expression);
            w.number(kVec2ObjectCode);
            w.number(offsets[r.object]);
        }
        w.number(uint32_t(resort.size()));
        for (size_t object : resort)
            w.number(offsets[object]);
        init = w.bytes();

        PackedWords d;
        for (const Record& r : records) {
            d.text(scriptPath(r.module));
            d.text(r.path);
        }
        for (const ObjectRecord& r : objectRecords) {
            d.text(scriptPath(r.module));
            d.text(r.path);
        }
        debug = d.bytes();
    }
};

// Every expression of the tree (keys and values), each text checked once.
void checkExpressions(const Node& node, const ExpressionCheck& check, std::set<std::string>& done) {
    const auto one = [&](const Node& n) {
        if (n.kind != Node::Expr || !done.insert(n.text).second)
            return;
        std::string why;
        if (!check(n.text, why))
            throw SyntaxError("\"" + n.text + "\" isn't a valid Lua expression" + (why.empty() ? "" : ": " + why), n.at);
    };
    for (const Node& v : node.array) {
        one(v);
        checkExpressions(v, check, done);
    }
    for (size_t i = 0; i < node.keys.size(); ++i) {
        one(node.keys[i]);
        one(node.values[i]);
        checkExpressions(node.values[i], check, done);
    }
}

} // namespace

bool isBlob(const std::string& data) {
    return data.size() >= 16 && Reader::u32(data, 0) == kMagic;
}

bool decompile(const std::string& blob, const std::string& init, std::string& source, std::string& error) {
    try {
        Reader r(blob, init);
        r.read();
        std::string out =
            "-- Flat Lua data (flatluadata.blob.dat + flatluadata.init.blob.luadata), decompiled by Blobset Tools.\n"
            "-- The game's script-config tables, by module. Values the game works out when it starts (native enums,\n"
            "-- other modules' values, vectors made from other values) are written as the expressions it evaluates.\n"
            "-- Save to Mods compiles this back into the three flatluadata files.\n\n";
        for (const auto& [name, module] : r.imports)
            out += "local " + name + " = import(" + luaString(module) + ")\n";
        if (!r.imports.empty())
            out += "\n";
        out += "return " + r.object(0, 0) + "\n";
        source = std::move(out);
        return true;
    } catch (const std::exception& ex) {
        error = ex.what();
        return false;
    }
}

std::string scriptRootOf(const std::string& debug) {
    // The strings are null terminated: the first script path ("rll4/script-config/app/x.lua") up to "script-config/".
    const std::string marker = "script-config/";
    for (size_t at = debug.find(marker); at != std::string::npos; at = debug.find(marker, at + 1)) {
        size_t start = at;
        while (start > 0 && debug[start - 1] != '\0' && static_cast<unsigned char>(debug[start - 1]) >= 0x20)
            --start;
        const size_t end = debug.find('\0', at);
        const std::string path = debug.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (path.size() > 4 && path.compare(path.size() - 4, 4, ".lua") == 0)
            return debug.substr(start, at - start);
    }
    return kDefaultScriptRoot;
}

bool compile(const std::string& source, Compiled& out, std::string& error, int& line, const ExpressionCheck& check,
             const std::string& scriptRoot) {
    line = 0;
    try {
        Parser parser(source);
        const Node root = parser.document();
        if (check) {
            std::set<std::string> done;
            checkExpressions(root, check, done);
        }
        Writer writer;
        writer.scriptRoot = scriptRoot;
        writer.write(parser.imports, root);
        out.blob = std::move(writer.blob);
        out.init = std::move(writer.init);
        out.debug = std::move(writer.debug);
        return true;
    } catch (const SyntaxError& ex) {
        error = ex.what();
        line = 1 + int(std::count(source.begin(), source.begin() + std::min(ex.at, source.size()), '\n'));
        return false;
    } catch (const std::exception& ex) {
        error = ex.what();
        return false;
    }
}

} // namespace FlatLuaData
