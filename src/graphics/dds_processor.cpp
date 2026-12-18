#include "dds_processor.h"

// ===================================================================
// PURE CLEAN MINGW GCC COMPATIBILITY LAYER
// ===================================================================
// 1. Force DirectXMath to compile in clean C++ standalone mode.
// This bypasses MSVC asm blocks and removes the inline CPUID clash completely!
#ifndef _XM_NO_INTRINSICS_
#define _XM_NO_INTRINSICS_
#endif

// 2. Enforce structural cross-platform runtime definitions
#ifndef HAVE_DIRECTXMATH
#define HAVE_DIRECTXMATH
#endif

// 3. Bring in the local project dependencies sequentially
#include <DirectXMath.h>
#include <DirectXPackedVector.h>
#include "DirectXTex.h"
// ===================================================================

#include <QImage>
#include <QByteArray>
#include <QDebug>
#include <QString>

#include <algorithm>

QImage DdsProcessor::decodeDdsToQImage(const QByteArray &ddsFileData) {
    using namespace DirectX;

    TexMetadata metadata;
    ScratchImage rawImage;

    // Load raw DDS bytes array directly from current memory allocations
    HRESULT hr = LoadFromDDSMemory(
        reinterpret_cast<const uint8_t*>(ddsFileData.constData()),
        static_cast<size_t>(ddsFileData.size()),
        DDS_FLAGS_NONE,
        &metadata,
        rawImage
        );

    if (FAILED(hr)) {
        qWarning() << "DirectXTex failed to parse the DDS layout/headers.";
        return QImage();
    }

    ScratchImage decompressedImage;
    const Image* finalImagePtr = rawImage.GetImage(0, 0, 0);
    if (!finalImagePtr) return QImage();

    // Only the top mip of the first image is shown, so only that one is decompressed / converted
    // (not every mip level, array slice and cube face).
    if (IsCompressed(metadata.format)) {
        hr = Decompress(*finalImagePtr, DXGI_FORMAT_R8G8B8A8_UNORM, decompressedImage);

        if (FAILED(hr)) {
            qWarning() << "Failed to decompress block-compressed DXT/BC texture formats.";
            return QImage();
        }

        finalImagePtr = decompressedImage.GetImage(0, 0, 0);
        metadata = decompressedImage.GetMetadata();
    }
    else if (metadata.format != DXGI_FORMAT_R8G8B8A8_UNORM && metadata.format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) {
        hr = Convert(*finalImagePtr, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_FILTER_DEFAULT, 0, decompressedImage);

        if (FAILED(hr)) {
            qWarning() << "Failed to convert raw color format spaces to standard RGBA structures.";
            return QImage();
        }

        finalImagePtr = decompressedImage.GetImage(0, 0, 0);
        metadata = decompressedImage.GetMetadata();
    }

    if (!finalImagePtr) return QImage();

    // Map pixels directly into standard Qt linear output canvases properties
    QImage resultImg(
        finalImagePtr->pixels,
        static_cast<int>(metadata.width),
        static_cast<int>(metadata.height),
        static_cast<int>(finalImagePtr->rowPitch),
        QImage::Format_RGBA8888
        );

    return resultImg.copy(); // Deep copy detaches memory frames securely
}

namespace {

// The DDS file's pixel format block: FourCC when the header has one ("DXT5", "ATI2", "DX10", ...).
QByteArray fourCC(const QByteArray& dds) {
    constexpr int kPixelFormatFlags = 80, kFourCC = 84, kDdpfFourCC = 0x4;
    if (dds.size() < 128 || !dds.startsWith("DDS "))
        return {};
    const auto flags = static_cast<quint32>(static_cast<uchar>(dds[kPixelFormatFlags]))
                       | static_cast<quint32>(static_cast<uchar>(dds[kPixelFormatFlags + 1])) << 8;
    return (flags & kDdpfFourCC) ? dds.mid(kFourCC, 4) : QByteArray();
}

size_t fullChainLevels(size_t width, size_t height) {
    size_t levels = 1;
    for (size_t size = std::max(width, height); size > 1; size >>= 1)
        ++levels;
    return levels;
}

} // namespace

QString DdsProcessor::formatName(int dxgiFormat) {
    using namespace DirectX;
    switch (static_cast<DXGI_FORMAT>(dxgiFormat)) {
    case DXGI_FORMAT_BC1_UNORM: return QStringLiteral("BC1 (DXT1)");
    case DXGI_FORMAT_BC1_UNORM_SRGB: return QStringLiteral("BC1 sRGB");
    case DXGI_FORMAT_BC2_UNORM: return QStringLiteral("BC2 (DXT3)");
    case DXGI_FORMAT_BC2_UNORM_SRGB: return QStringLiteral("BC2 sRGB");
    case DXGI_FORMAT_BC3_UNORM: return QStringLiteral("BC3 (DXT5)");
    case DXGI_FORMAT_BC3_UNORM_SRGB: return QStringLiteral("BC3 sRGB");
    case DXGI_FORMAT_BC4_UNORM: return QStringLiteral("BC4 (ATI1)");
    case DXGI_FORMAT_BC4_SNORM: return QStringLiteral("BC4 signed");
    case DXGI_FORMAT_BC5_UNORM: return QStringLiteral("BC5 (ATI2)");
    case DXGI_FORMAT_BC5_SNORM: return QStringLiteral("BC5 signed");
    case DXGI_FORMAT_BC6H_UF16: return QStringLiteral("BC6H");
    case DXGI_FORMAT_BC6H_SF16: return QStringLiteral("BC6H signed");
    case DXGI_FORMAT_BC7_UNORM: return QStringLiteral("BC7");
    case DXGI_FORMAT_BC7_UNORM_SRGB: return QStringLiteral("BC7 sRGB");
    case DXGI_FORMAT_B8G8R8A8_UNORM: return QStringLiteral("B8G8R8A8");
    case DXGI_FORMAT_B8G8R8X8_UNORM: return QStringLiteral("B8G8R8X8");
    case DXGI_FORMAT_R8G8B8A8_UNORM: return QStringLiteral("R8G8B8A8");
    case DXGI_FORMAT_B5G6R5_UNORM: return QStringLiteral("B5G6R5");
    case DXGI_FORMAT_B5G5R5A1_UNORM: return QStringLiteral("B5G5R5A1");
    case DXGI_FORMAT_B4G4R4A4_UNORM: return QStringLiteral("B4G4R4A4");
    case DXGI_FORMAT_R8_UNORM: return QStringLiteral("R8");
    case DXGI_FORMAT_A8_UNORM: return QStringLiteral("A8");
    case DXGI_FORMAT_R8G8_UNORM: return QStringLiteral("R8G8");
    default: return QStringLiteral("DXGI format %1").arg(dxgiFormat);
    }
}

QByteArray DdsProcessor::encodeLike(const QImage &image, const QByteArray &like, QString *error, QString *description) {
    using namespace DirectX;
    const auto fail = [error](const QString& why) {
        if (error)
            *error = why;
        return QByteArray();
    };
    if (image.isNull())
        return fail(QStringLiteral("the image couldn't be read."));

    TexMetadata original;
    if (FAILED(GetMetadataFromDDSMemory(reinterpret_cast<const uint8_t*>(like.constData()), size_t(like.size()),
                                        DDS_FLAGS_NONE, original)))
        return fail(QStringLiteral("the texture it replaces isn't a DDS that can be read."));
    if (original.dimension != TEX_DIMENSION_TEXTURE2D || original.arraySize != 1 || original.depth != 1
        || original.IsCubemap())
        return fail(QStringLiteral("the texture it replaces is a cube map, volume or array: replace it with a .dds."));

    // The format to make: a typeless one is written as its UNORM form, then labelled typeless again.
    const DXGI_FORMAT target = original.format;
    const DXGI_FORMAT makeAs = IsTypeless(target) ? MakeTypelessUNORM(target) : target;
    if (IsPlanar(makeAs) || IsVideo(makeAs) || IsPalettized(makeAs))
        return fail(QStringLiteral("the texture it replaces is in a format (%1) a PNG can't be made into.")
                        .arg(formatName(int(target))));

    // The source: 8 bit RGBA, sRGB when the target is (so the colours aren't converted on the way).
    const QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);
    Image source{};
    source.width = size_t(rgba.width());
    source.height = size_t(rgba.height());
    source.format = IsSRGB(makeAs) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    source.rowPitch = size_t(rgba.bytesPerLine());
    source.slicePitch = source.rowPitch * source.height;
    source.pixels = const_cast<uint8_t*>(rgba.constBits());

    // Mip maps like the original: a full chain when it has one, else as many as it has (as far as the size allows).
    const size_t possible = fullChainLevels(source.width, source.height);
    size_t levels = 1;
    if (original.mipLevels > 1)
        levels = original.mipLevels >= fullChainLevels(original.width, original.height) ? possible
                                                                                        : std::min(original.mipLevels, possible);
    ScratchImage mipped;
    const Image* images = &source;
    size_t imageCount = 1;
    TexMetadata meta{};
    meta.width = source.width;
    meta.height = source.height;
    meta.depth = 1;
    meta.arraySize = 1;
    meta.mipLevels = 1;
    meta.format = source.format;
    meta.dimension = TEX_DIMENSION_TEXTURE2D;
    if (levels > 1) {
        if (FAILED(GenerateMipMaps(source, TEX_FILTER_FORCE_NON_WIC | TEX_FILTER_LINEAR, levels, mipped)))
            return fail(QStringLiteral("its mip maps couldn't be made."));
        images = mipped.GetImages();
        imageCount = mipped.GetImageCount();
        meta = mipped.GetMetadata();
    }

    // The pixel format: block compressed (BC1 - BC7) or converted.
    ScratchImage made;
    HRESULT hr = S_OK;
    if (IsCompressed(makeAs))
        hr = Compress(images, imageCount, meta, makeAs, TEX_COMPRESS_BC7_QUICK, TEX_THRESHOLD_DEFAULT, made);
    else if (makeAs != meta.format)
        hr = Convert(images, imageCount, meta, makeAs, TEX_FILTER_FORCE_NON_WIC | TEX_FILTER_DEFAULT,
                     TEX_THRESHOLD_DEFAULT, made);
    else if (levels > 1)
        made = std::move(mipped);   // Already the format (R8G8B8A8).
    else
        hr = made.InitializeFromImage(source);
    if (FAILED(hr))
        return fail(QStringLiteral("it couldn't be converted to %1.").arg(formatName(int(target))));
    if (makeAs != target)
        made.OverrideFormat(target);

    // The same kind of header as the original: DX10 when it has one; the original's FourCC for the same format
    // (older games read "ATI2", not "BC5U").
    const QByteArray originalFourCC = fourCC(like);
    const DDS_FLAGS flags = originalFourCC == "DX10" ? DDS_FLAGS_FORCE_DX10_EXT : DDS_FLAGS_NONE;
    Blob blob;
    if (FAILED(SaveToDDSMemory(made.GetImages(), made.GetImageCount(), made.GetMetadata(), flags, blob)))
        return fail(QStringLiteral("the .dds couldn't be written."));
    QByteArray out(static_cast<const char*>(static_cast<const void*>(blob.GetBufferPointer())), qsizetype(blob.GetBufferSize()));
    const QByteArray madeFourCC = fourCC(out);
    if (!originalFourCC.isEmpty() && originalFourCC != "DX10" && !madeFourCC.isEmpty() && madeFourCC != "DX10"
        && madeFourCC != originalFourCC)
        out.replace(84, 4, originalFourCC);

    if (description)
        *description = QStringLiteral("%1, %2 x %3, %4 mip%5")
                           .arg(formatName(int(target))).arg(source.width).arg(source.height)
                           .arg(made.GetMetadata().mipLevels).arg(made.GetMetadata().mipLevels == 1 ? "" : "s");
    return out;
}
