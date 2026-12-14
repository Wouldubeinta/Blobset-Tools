#include "rig_file.h"

#include <QtEndian>

#include <cmath>
#include <cstring>

using namespace Qt::StringLiterals;

namespace {

constexpr quint32 kRigMagic = 0x12345678u;
constexpr qint64 kHeader = 16;
constexpr qint64 kJoint = 100;

bool bigEndianRig(const QByteArray& data) {
    return data.size() >= 16 && qFromBigEndian<quint32>(data.constData()) == kRigMagic;
}

quint32 u32(const QByteArray& data, qint64 at, bool big) {
    return big ? qFromBigEndian<quint32>(data.constData() + at) : qFromLittleEndian<quint32>(data.constData() + at);
}

float f32(const QByteArray& data, qint64 at, bool big) {
    const quint32 bits = u32(data, at, big);
    float value;
    std::memcpy(&value, &bits, 4);
    return value;
}

} // namespace

bool RigFile::isRig(const QByteArray& data) {
    return data.size() >= kHeader
           && (qFromLittleEndian<quint32>(data.constData()) == kRigMagic || bigEndianRig(data));
}

bool RigFile::parse(const QByteArray& data, QString* error) {
    joints.clear();
    const auto failWith = [error](const QString& message) {
        if (error)
            *error = message;
        return false;
    };
    if (!isRig(data))
        return failWith(u"Not a rig file."_s);
    const bool big = bigEndianRig(data);
    const quint32 count = u32(data, 12, big);
    if (count == 0 || count > 4096 || kHeader + kJoint * qint64(count) > data.size())
        return failWith(u"The rig's joint table doesn't fit the file (%1 joints)."_s.arg(count));

    // Layout 0: name, matrix, i16 parent (RL26). Layout 1: name, i32 parent, matrix (RLL4).
    for (int layout = 0; layout < 2; ++layout) {
        QList<Joint> out;
        bool affine = true;
        for (quint32 i = 0; i < count && affine; ++i) {
            const qint64 at = kHeader + kJoint * qint64(i);
            Joint joint;
            const QByteArray name = data.mid(at, 32);
            joint.name = QString::fromLatin1(name.left(name.indexOf('\0') >= 0 ? name.indexOf('\0') : 32));
            const qint64 matrix = at + (layout == 0 ? 32 : 36);
            for (int k = 0; k < 16; ++k)
                joint.local[k] = f32(data, matrix + 4 * k, big);
            const qint64 parentAt = layout == 0 ? at + 96 : at + 32;
            const int parent = layout == 0 ? int(qint16(big ? qFromBigEndian<quint16>(data.constData() + parentAt)
                                                            : qFromLittleEndian<quint16>(data.constData() + parentAt)))
                                           : int(qint32(u32(data, parentAt, big)));
            joint.parent = parent >= 0 && parent < int(i) ? parent : -1;
            for (int k = 0; k < 16; ++k)
                affine = affine && std::isfinite(joint.local[k]);
            affine = affine && std::fabs(joint.local[3]) < 1e-4f && std::fabs(joint.local[7]) < 1e-4f
                     && std::fabs(joint.local[11]) < 1e-4f && std::fabs(joint.local[15] - 1.0f) < 1e-4f;
            out.append(joint);
        }
        if (affine) {
            joints = out;
            return true;
        }
    }
    return failWith(u"The rig's joints aren't in a layout this knows."_s);
}
