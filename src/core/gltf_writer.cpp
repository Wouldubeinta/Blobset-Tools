#include "gltf_writer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>

namespace Gltf {

namespace {

constexpr int kFloat = 5126, kUnsignedShort = 5123, kUnsignedInt = 5125, kUnsignedByte = 5121;
constexpr int kArrayBuffer = 34962, kElementArrayBuffer = 34963;

std::string quoted(const std::string& s) {
    std::string out = "\"";
    for (const unsigned char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char buffer[8];
                std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
                out += buffer;
            } else {
                out += char(c);   // UTF-8 passes through.
            }
        }
    }
    return out + "\"";
}

std::string number(double v) {
    if (!std::isfinite(v))
        v = 0;
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%.9g", v);
    return buffer;
}

std::string numbers(const float* v, int n) {
    std::string out = "[";
    for (int i = 0; i < n; ++i)
        out += (i ? "," : "") + number(v[i]);
    return out + "]";
}

std::string join(const std::vector<std::string>& items) {
    std::string out = "[";
    for (size_t i = 0; i < items.size(); ++i)
        out += (i ? "," : "") + items[i];
    return out + "]";
}

std::string extrasJson(const Extras& extras) {
    std::string out = "{";
    for (size_t i = 0; i < extras.size(); ++i)
        out += (i ? "," : "") + quoted(extras[i].first) + ":" + quoted(extras[i].second);
    return out + "}";
}

// The binary chunk and the buffer views / accessors that point into it.
class Builder {
public:
    std::vector<uint8_t> bin;
    std::vector<std::string> views, accessors;

    int view(const void* data, size_t bytes, int target = 0) {
        while (bin.size() % 4)
            bin.push_back(0);
        const size_t offset = bin.size();
        const auto* p = static_cast<const uint8_t*>(data);
        bin.insert(bin.end(), p, p + bytes);
        std::string v = "{\"buffer\":0,\"byteOffset\":" + std::to_string(offset) + ",\"byteLength\":" + std::to_string(bytes);
        if (target)
            v += ",\"target\":" + std::to_string(target);
        views.push_back(v + "}");
        return int(views.size()) - 1;
    }

    int accessor(int view, int componentType, size_t count, const char* type, bool normalized = false,
                 const std::string& minMax = std::string(), const std::string& extra = std::string()) {
        std::string a = "{";
        if (view >= 0)
            a += "\"bufferView\":" + std::to_string(view) + ",";
        a += "\"componentType\":" + std::to_string(componentType) + ",\"count\":" + std::to_string(count)
             + ",\"type\":\"" + type + "\"";
        if (normalized)
            a += ",\"normalized\":true";
        a += minMax + extra + "}";
        accessors.push_back(a);
        return int(accessors.size()) - 1;
    }

    // Float elements of `n` components, with their min / max (POSITION needs them).
    int floats(const std::vector<float>& data, int n, const char* type, bool bounds, int target = kArrayBuffer) {
        const size_t count = data.size() / size_t(n);
        const int v = view(data.data(), data.size() * sizeof(float), target);
        std::string mm;
        if (bounds && count > 0) {
            std::vector<float> lo(size_t(n), INFINITY), hi(size_t(n), -INFINITY);
            for (size_t i = 0; i < count; ++i)
                for (int c = 0; c < n; ++c) {
                    lo[size_t(c)] = std::min(lo[size_t(c)], data[i * size_t(n) + size_t(c)]);
                    hi[size_t(c)] = std::max(hi[size_t(c)], data[i * size_t(n) + size_t(c)]);
                }
            mm = ",\"min\":" + numbers(lo.data(), n) + ",\"max\":" + numbers(hi.data(), n);
        }
        return accessor(v, kFloat, count, type, false, mm);
    }
};

// A column major matrix as translation, rotation (quaternion x y z w) and scale.
void decompose(const float m[16], float t[3], float r[4], float s[3]) {
    t[0] = m[12];
    t[1] = m[13];
    t[2] = m[14];
    float c[3][3];
    for (int k = 0; k < 3; ++k) {
        s[k] = std::sqrt(m[k * 4] * m[k * 4] + m[k * 4 + 1] * m[k * 4 + 1] + m[k * 4 + 2] * m[k * 4 + 2]);
        if (s[k] < 1e-12f)
            s[k] = 1e-12f;
    }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[4] * (m[1] * m[10] - m[2] * m[9])
                      + m[8] * (m[1] * m[6] - m[2] * m[5]);
    if (det < 0)
        s[0] = -s[0];
    for (int k = 0; k < 3; ++k)
        for (int j = 0; j < 3; ++j)
            c[k][j] = m[k * 4 + j] / s[k];   // c[column][row]
    // Rotation matrix R(row, col) = c[col][row].
    const auto R = [&](int row, int col) { return c[col][row]; };
    const float trace = R(0, 0) + R(1, 1) + R(2, 2);
    float x, y, z, w;
    if (trace > 0) {
        const float k = 0.5f / std::sqrt(trace + 1.0f);
        w = 0.25f / k;
        x = (R(2, 1) - R(1, 2)) * k;
        y = (R(0, 2) - R(2, 0)) * k;
        z = (R(1, 0) - R(0, 1)) * k;
    } else if (R(0, 0) > R(1, 1) && R(0, 0) > R(2, 2)) {
        const float k = 2.0f * std::sqrt(1.0f + R(0, 0) - R(1, 1) - R(2, 2));
        w = (R(2, 1) - R(1, 2)) / k;
        x = 0.25f * k;
        y = (R(0, 1) + R(1, 0)) / k;
        z = (R(0, 2) + R(2, 0)) / k;
    } else if (R(1, 1) > R(2, 2)) {
        const float k = 2.0f * std::sqrt(1.0f + R(1, 1) - R(0, 0) - R(2, 2));
        w = (R(0, 2) - R(2, 0)) / k;
        x = (R(0, 1) + R(1, 0)) / k;
        y = 0.25f * k;
        z = (R(1, 2) + R(2, 1)) / k;
    } else {
        const float k = 2.0f * std::sqrt(1.0f + R(2, 2) - R(0, 0) - R(1, 1));
        w = (R(1, 0) - R(0, 1)) / k;
        x = (R(0, 2) + R(2, 0)) / k;
        y = (R(1, 2) + R(2, 1)) / k;
        z = 0.25f * k;
    }
    const float length = std::sqrt(x * x + y * y + z * z + w * w);
    r[0] = length > 0 ? x / length : 0;
    r[1] = length > 0 ? y / length : 0;
    r[2] = length > 0 ? z / length : 0;
    r[3] = length > 0 ? w / length : 1;
}

std::string textureInfo(const TextureRef& t, const char* scaleKey, size_t images) {
    if (t.image < 0 || size_t(t.image) >= images)
        return {};
    std::string out = "{\"index\":" + std::to_string(t.image);
    if (t.texCoord)
        out += ",\"texCoord\":" + std::to_string(t.texCoord);
    if (scaleKey && t.scale != 1.0f)
        out += std::string(",\"") + scaleKey + "\":" + number(t.scale);
    return out + "}";
}

bool fail(std::string* error, const std::string& message) {
    if (error)
        *error = message;
    return false;
}

} // namespace

void multiply(const float a[16], const float b[16], float out[16]) {
    float r[16];
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row) {
            float sum = 0;
            for (int k = 0; k < 4; ++k)
                sum += a[k * 4 + row] * b[col * 4 + k];
            r[col * 4 + row] = sum;
        }
    std::memcpy(out, r, sizeof r);
}

bool invert(const float m[16], float out[16]) {
    double inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    const double det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (std::fabs(det) < 1e-20)
        return false;
    for (int i = 0; i < 16; ++i)
        out[i] = float(inv[i] / det);
    return true;
}

std::vector<uint8_t> toGlb(const Scene& scene, std::string* error) {
    Builder b;
    std::vector<std::string> nodes, rootChildren, meshesJson, skinsJson;

    // ---- Skins: the joints as nodes (each skin's after the root node), their inverse bind matrices.
    nodes.emplace_back();   // The root: filled in at the end.
    std::vector<int> skinFirstNode;
    for (const Skin& skin : scene.skins) {
        const int first = int(nodes.size());
        skinFirstNode.push_back(first);
        const size_t n = skin.joints.size();
        std::vector<std::vector<int>> kids(n);
        std::vector<std::array<float, 16>> world(n);
        std::vector<float> inverse(n * 16);
        for (size_t j = 0; j < n; ++j) {
            const Joint& joint = skin.joints[j];
            if (joint.parent >= int(j))
                return fail(error, "A joint's parent comes after it (" + joint.name + ")."), std::vector<uint8_t>();
            if (joint.parent >= 0) {
                kids[size_t(joint.parent)].push_back(int(j));
                multiply(world[size_t(joint.parent)].data(), joint.local, world[j].data());
            } else {
                std::memcpy(world[j].data(), joint.local, sizeof joint.local);
            }
            if (joint.hasInverseBind)
                std::memcpy(&inverse[j * 16], joint.inverseBind, sizeof joint.inverseBind);
            else if (!invert(world[j].data(), &inverse[j * 16]))
                return fail(error, "Joint " + joint.name + " has a singular bind matrix."), std::vector<uint8_t>();
        }
        std::vector<std::string> jointNodes;
        int skeleton = -1;
        for (size_t j = 0; j < n; ++j) {
            const Joint& joint = skin.joints[j];
            float t[3], r[4], s[3];
            decompose(joint.local, t, r, s);
            for (float& k : s)
                k *= joint.poseScale;
            std::string node = "{\"name\":" + quoted(joint.name) + ",\"translation\":" + numbers(t, 3)
                               + ",\"rotation\":" + numbers(r, 4);
            if (std::fabs(s[0] - 1) > 1e-6f || std::fabs(s[1] - 1) > 1e-6f || std::fabs(s[2] - 1) > 1e-6f)
                node += ",\"scale\":" + numbers(s, 3);
            if (!kids[j].empty()) {
                std::vector<std::string> children;
                for (const int k : kids[j])
                    children.push_back(std::to_string(first + k));
                node += ",\"children\":" + join(children);
            }
            nodes.push_back(node + "}");
            jointNodes.push_back(std::to_string(first + int(j)));
            if (joint.parent < 0) {
                rootChildren.push_back(std::to_string(first + int(j)));
                if (skeleton < 0)
                    skeleton = first + int(j);
            }
        }
        const int ibm = b.accessor(b.view(inverse.data(), inverse.size() * sizeof(float)), kFloat, n, "MAT4");
        std::string s = "{\"name\":" + quoted(skin.name) + ",\"joints\":" + join(jointNodes)
                        + ",\"inverseBindMatrices\":" + std::to_string(ibm);
        if (skeleton >= 0)
            s += ",\"skeleton\":" + std::to_string(skeleton);
        skinsJson.push_back(s + "}");
    }

    // ---- Meshes.
    for (const Mesh& mesh : scene.meshes) {
        const size_t count = mesh.positions.size() / 3;
        if (count == 0 || mesh.primitives.empty())
            continue;
        std::string attributes = "\"POSITION\":" + std::to_string(b.floats(mesh.positions, 3, "VEC3", true));
        if (mesh.normals.size() == count * 3) {
            std::vector<float> n = mesh.normals;
            for (size_t v = 0; v < count; ++v) {
                float* p = &n[v * 3];
                const float length = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
                if (length > 1e-12f && std::isfinite(length)) {
                    p[0] /= length;
                    p[1] /= length;
                    p[2] /= length;
                } else {
                    p[0] = 0;
                    p[1] = 1;
                    p[2] = 0;
                }
            }
            attributes += ",\"NORMAL\":" + std::to_string(b.floats(n, 3, "VEC3", false));
        }
        if (mesh.uv0.size() == count * 2)
            attributes += ",\"TEXCOORD_0\":" + std::to_string(b.floats(mesh.uv0, 2, "VEC2", false));
        if (mesh.uv1.size() == count * 2)
            attributes += ",\"TEXCOORD_1\":" + std::to_string(b.floats(mesh.uv1, 2, "VEC2", false));
        if (mesh.colours.size() == count * 4)
            attributes += ",\"COLOR_0\":"
                          + std::to_string(b.accessor(b.view(mesh.colours.data(), mesh.colours.size(), kArrayBuffer),
                                                      kUnsignedByte, count, "VEC4", true));
        if (mesh.masks.size() == count * 4) {
            std::vector<float> masks(mesh.masks.size());
            for (size_t i = 0; i < masks.size(); ++i)
                masks[i] = mesh.masks[i] / 255.0f;
            attributes += ",\"_MASKS\":" + std::to_string(b.floats(masks, 4, "VEC4", false));
        }
        const bool skinned = mesh.skin >= 0 && size_t(mesh.skin) < scene.skins.size() && mesh.influences > 0
                             && mesh.joints.size() == count * size_t(mesh.influences)
                             && mesh.weights.size() == count * size_t(mesh.influences);
        if (skinned) {
            // Up to 4 influences: one set, up to 8: two. Weights summed to 1; unused slots use joint 0, weight 0.
            const int sets = mesh.influences > 4 ? 2 : 1;
            const size_t jointCount = scene.skins[size_t(mesh.skin)].joints.size();
            std::vector<uint16_t> joints(count * 4 * size_t(sets), 0);
            std::vector<float> weights(count * 4 * size_t(sets), 0.0f);
            for (size_t v = 0; v < count; ++v) {
                float sum = 0;
                for (int k = 0; k < mesh.influences; ++k) {
                    const float w = mesh.weights[v * size_t(mesh.influences) + size_t(k)];
                    const uint16_t j = mesh.joints[v * size_t(mesh.influences) + size_t(k)];
                    if (w > 0 && std::isfinite(w) && j < jointCount) {
                        joints[v * 4 * size_t(sets) + size_t(k)] = j;
                        weights[v * 4 * size_t(sets) + size_t(k)] = w;
                        sum += w;
                    }
                }
                if (sum <= 0)
                    weights[v * 4 * size_t(sets)] = 1.0f;   // Unweighted: follows the first joint.
                else
                    for (int k = 0; k < 4 * sets; ++k)
                        weights[v * 4 * size_t(sets) + size_t(k)] /= sum;
            }
            for (int set = 0; set < sets; ++set) {
                std::vector<uint16_t> j(count * 4);
                std::vector<float> w(count * 4);
                for (size_t v = 0; v < count; ++v)
                    for (int k = 0; k < 4; ++k) {
                        j[v * 4 + size_t(k)] = joints[v * 4 * size_t(sets) + size_t(set * 4 + k)];
                        w[v * 4 + size_t(k)] = weights[v * 4 * size_t(sets) + size_t(set * 4 + k)];
                    }
                attributes += ",\"JOINTS_" + std::to_string(set) + "\":"
                              + std::to_string(b.accessor(b.view(j.data(), j.size() * 2, kArrayBuffer), kUnsignedShort,
                                                          count, "VEC4"));
                attributes += ",\"WEIGHTS_" + std::to_string(set) + "\":" + std::to_string(b.floats(w, 4, "VEC4", false));
            }
        }

        // Blend shapes: sparse POSITION offsets (only the vertices a shape moves are stored).
        std::vector<std::string> targets, targetNames, defaultWeights;
        for (const MorphTarget& morph : mesh.morphs) {
            std::map<uint32_t, std::array<float, 3>> moved;
            for (size_t i = 0; i < morph.vertices.size() && i * 3 + 2 < morph.deltas.size(); ++i) {
                if (morph.vertices[i] >= count)
                    continue;
                auto& d = moved[morph.vertices[i]];
                for (int c = 0; c < 3; ++c)
                    d[size_t(c)] += std::isfinite(morph.deltas[i * 3 + size_t(c)]) ? morph.deltas[i * 3 + size_t(c)] : 0.0f;
            }
            if (moved.empty())
                continue;
            std::vector<uint32_t> indices;
            std::vector<float> values;
            float lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0};   // Unlisted vertices don't move.
            if (moved.size() == count)
                for (int c = 0; c < 3; ++c) {
                    lo[c] = INFINITY;
                    hi[c] = -INFINITY;
                }
            for (const auto& [vertex, d] : moved) {
                indices.push_back(vertex);
                for (int c = 0; c < 3; ++c) {
                    values.push_back(d[size_t(c)]);
                    lo[c] = std::min(lo[c], d[size_t(c)]);
                    hi[c] = std::max(hi[c], d[size_t(c)]);
                }
            }
            const int indexView = b.view(indices.data(), indices.size() * 4);
            const int valueView = b.view(values.data(), values.size() * 4);
            const std::string sparse = ",\"sparse\":{\"count\":" + std::to_string(indices.size())
                                       + ",\"indices\":{\"bufferView\":" + std::to_string(indexView)
                                       + ",\"componentType\":" + std::to_string(kUnsignedInt)
                                       + "},\"values\":{\"bufferView\":" + std::to_string(valueView) + "}}";
            const int accessor = b.accessor(-1, kFloat, count, "VEC3", false,
                                            ",\"min\":" + numbers(lo, 3) + ",\"max\":" + numbers(hi, 3), sparse);
            targets.push_back("{\"POSITION\":" + std::to_string(accessor) + "}");
            targetNames.push_back(quoted(morph.name));
            defaultWeights.push_back(number(morph.weight));
        }

        std::vector<std::string> primitives;
        for (const Primitive& primitive : mesh.primitives) {
            if (primitive.indices.size() < 3)
                continue;
            uint32_t highest = 0;
            for (const uint32_t i : primitive.indices) {
                if (i >= count)
                    return fail(error, "Mesh " + mesh.name + " has an index out of range."), std::vector<uint8_t>();
                highest = std::max(highest, i);
            }
            const size_t triangles = primitive.indices.size() / 3 * 3;
            int accessor;
            if (highest < 0xFFFF) {
                std::vector<uint16_t> narrow(primitive.indices.begin(), primitive.indices.begin() + long(triangles));
                accessor = b.accessor(b.view(narrow.data(), narrow.size() * 2, kElementArrayBuffer), kUnsignedShort,
                                      triangles, "SCALAR");
            } else {
                accessor = b.accessor(b.view(primitive.indices.data(), triangles * 4, kElementArrayBuffer), kUnsignedInt,
                                      triangles, "SCALAR");
            }
            std::string p = "{\"attributes\":{" + attributes + "},\"indices\":" + std::to_string(accessor) + ",\"mode\":4";
            if (primitive.material >= 0 && size_t(primitive.material) < scene.materials.size())
                p += ",\"material\":" + std::to_string(primitive.material);
            if (!targets.empty())
                p += ",\"targets\":" + join(targets);
            primitives.push_back(p + "}");
        }
        if (primitives.empty())
            continue;
        Extras extras = mesh.extras;
        std::string m = "{\"name\":" + quoted(mesh.name) + ",\"primitives\":" + join(primitives);
        if (!targets.empty())
            m += ",\"weights\":" + join(defaultWeights);
        std::string extrasText = extrasJson(extras);
        if (!targetNames.empty())
            extrasText = extrasText.substr(0, extrasText.size() - 1) + (extras.empty() ? "" : ",")
                         + "\"targetNames\":" + join(targetNames) + "}";
        if (extrasText != "{}")
            m += ",\"extras\":" + extrasText;
        meshesJson.push_back(m + "}");

        std::string node = "{\"name\":" + quoted(mesh.name) + ",\"mesh\":" + std::to_string(meshesJson.size() - 1);
        if (skinned)
            node += ",\"skin\":" + std::to_string(mesh.skin);
        nodes.push_back(node + "}");
        rootChildren.push_back(std::to_string(nodes.size() - 1));
    }
    if (meshesJson.empty())
        return fail(error, "There's no mesh to write."), std::vector<uint8_t>();

    // ---- Images, textures, materials.
    std::vector<std::string> imagesJson, texturesJson, materialsJson;
    for (size_t i = 0; i < scene.images.size(); ++i) {
        const Image& image = scene.images[i];
        const int v = b.view(image.data.data(), image.data.size());
        imagesJson.push_back("{\"name\":" + quoted(image.name) + ",\"mimeType\":" + quoted(image.mimeType)
                             + ",\"bufferView\":" + std::to_string(v) + "}");
        texturesJson.push_back("{\"sampler\":0,\"source\":" + std::to_string(i) + "}");
    }
    for (const Material& material : scene.materials) {
        std::string pbr = "{\"baseColorFactor\":" + numbers(material.baseColor, 4) + ",\"metallicFactor\":"
                          + number(material.metallic) + ",\"roughnessFactor\":" + number(material.roughness);
        if (const std::string t = textureInfo(material.baseColorTexture, nullptr, scene.images.size()); !t.empty())
            pbr += ",\"baseColorTexture\":" + t;
        if (const std::string t = textureInfo(material.metallicRoughnessTexture, nullptr, scene.images.size()); !t.empty())
            pbr += ",\"metallicRoughnessTexture\":" + t;
        std::string m = "{\"name\":" + quoted(material.name) + ",\"pbrMetallicRoughness\":" + pbr + "}";
        if (const std::string t = textureInfo(material.normalTexture, "scale", scene.images.size()); !t.empty())
            m += ",\"normalTexture\":" + t;
        if (const std::string t = textureInfo(material.occlusionTexture, "strength", scene.images.size()); !t.empty())
            m += ",\"occlusionTexture\":" + t;
        if (const std::string t = textureInfo(material.emissiveTexture, nullptr, scene.images.size()); !t.empty())
            m += ",\"emissiveTexture\":" + t;
        if (material.emissive[0] > 0 || material.emissive[1] > 0 || material.emissive[2] > 0)
            m += ",\"emissiveFactor\":" + numbers(material.emissive, 3);
        if (material.alpha == Material::Alpha::Mask)
            m += ",\"alphaMode\":\"MASK\",\"alphaCutoff\":" + number(material.alphaCutoff);
        else if (material.alpha == Material::Alpha::Blend)
            m += ",\"alphaMode\":\"BLEND\"";
        if (material.doubleSided)
            m += ",\"doubleSided\":true";
        if (!material.extras.empty())
            m += ",\"extras\":" + extrasJson(material.extras);
        materialsJson.push_back(m + "}");
    }

    // ---- The document.
    nodes[0] = "{\"name\":" + quoted(scene.name.empty() ? std::string("Scene") : scene.name) + ",\"children\":" + join(rootChildren) + "}";
    std::string json = "{\"asset\":{\"version\":\"2.0\",\"generator\":" + quoted(scene.generator);
    if (!scene.copyright.empty())
        json += ",\"copyright\":" + quoted(scene.copyright);
    json += "},\"scene\":0,\"scenes\":[{\"name\":" + quoted(scene.name.empty() ? std::string("Scene") : scene.name)
            + ",\"nodes\":[0]";
    if (!scene.extras.empty())
        json += ",\"extras\":" + extrasJson(scene.extras);
    json += "}],\"nodes\":" + join(nodes) + ",\"meshes\":" + join(meshesJson);
    if (!skinsJson.empty())
        json += ",\"skins\":" + join(skinsJson);
    if (!materialsJson.empty())
        json += ",\"materials\":" + join(materialsJson);
    if (!imagesJson.empty())
        json += ",\"images\":" + join(imagesJson) + ",\"textures\":" + join(texturesJson)
                + ",\"samplers\":[{\"magFilter\":9729,\"minFilter\":9987,\"wrapS\":10497,\"wrapT\":10497}]";
    json += ",\"accessors\":" + join(b.accessors) + ",\"bufferViews\":" + join(b.views);
    while (b.bin.size() % 4)
        b.bin.push_back(0);
    json += ",\"buffers\":[{\"byteLength\":" + std::to_string(b.bin.size()) + "}]}";
    while (json.size() % 4)
        json += ' ';

    // ---- GLB: header, JSON chunk, BIN chunk.
    const uint64_t total = 12 + 8 + json.size() + 8 + b.bin.size();
    if (total > 0xFFFFFFFFull)
        return fail(error, "The model is too big for a .glb file (4 GB)."), std::vector<uint8_t>();
    std::vector<uint8_t> out;
    out.reserve(size_t(total));
    const auto put32 = [&out](uint32_t v) {
        for (int k = 0; k < 4; ++k)
            out.push_back(uint8_t(v >> (8 * k)));
    };
    put32(0x46546C67u);   // "glTF"
    put32(2);
    put32(uint32_t(total));
    put32(uint32_t(json.size()));
    put32(0x4E4F534Au);   // "JSON"
    out.insert(out.end(), json.begin(), json.end());
    put32(uint32_t(b.bin.size()));
    put32(0x004E4942u);   // "BIN"
    out.insert(out.end(), b.bin.begin(), b.bin.end());
    return out;
}

} // namespace Gltf
