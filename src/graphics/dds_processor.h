#ifndef DDS_PROCESSOR_H
#define DDS_PROCESSOR_H

#include <QByteArray>
#include <QImage>
#include <QString>

class DdsProcessor {
public:
    // The top mip level of the first image as RGBA8888 (null image when the DDS can't be read or converted).
    static QImage decodeDdsToQImage(const QByteArray &ddsFileData);

    // `image` (a PNG, ...) as a .dds in the same format as `like` (the texture it replaces): the same pixel format
    // (BC1 - BC7, B8G8R8A8, ...), mip maps when the original has them (a full chain when it has one, else as many),
    // and the same kind of header (DX9 FourCC / DX10). The image keeps its own size. Empty on failure, with the
    // reason in `error`; `description` (when given) gets e.g. "BC7, 1024 x 1024, 11 mips".
    static QByteArray encodeLike(const QImage &image, const QByteArray &like, QString *error = nullptr,
                                 QString *description = nullptr);
    // "BC7_UNORM" style name of a DXGI format number.
    static QString formatName(int dxgiFormat);
    // Xbox 360 textures: see x360_texture.h (X360::toDds / X360::fromDds).
};

#endif // DDS_PROCESSOR_H
