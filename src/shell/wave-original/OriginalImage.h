// SPDX-License-Identifier: GPL-2.0-or-later
// The firmware's two texture formats, decoded without image plugins: uncompressed TGA
// (type 2, 24/32-bit; rows in stored order, as the firmware uploads them whatever the origin
// bit says) and DDS (uncompressed 32-bit BGRA or DXT1/BC1, top mip level).
#pragma once
#include <QFile>
#include <QImage>
#include <QString>
#include <QtEndian>
#include <cstring>

inline QImage decodeOriginalImage(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    const QByteArray data = file.readAll();
    const auto* bytes = reinterpret_cast<const uint8_t*>(data.constData());
    const auto size = size_t(data.size());
    const auto le16 = [&](size_t at) { return qFromLittleEndian<uint16_t>(bytes + at); };
    const auto le32 = [&](size_t at) { return qFromLittleEndian<uint32_t>(bytes + at); };
    if (path.endsWith(".tga", Qt::CaseInsensitive)) {
        if (size < 18 || bytes[1] != 0 || bytes[2] != 2) return {};
        const int width = le16(12), height = le16(14), depth = bytes[16];
        const size_t start = 18 + bytes[0], pixel = size_t(depth / 8);
        if ((depth != 24 && depth != 32) || !width || !height || start + size_t(width) * height * pixel > size) return {};
        const bool alpha = depth == 32 && (bytes[17] & 15);
        QImage image(width, height, QImage::Format_RGBA8888);
        for (int y = 0; y < height; ++y) {
            const uint8_t* source = bytes + start + size_t(y) * width * pixel;
            uint8_t* target = image.scanLine(y);
            for (int x = 0; x < width; ++x, source += pixel, target += 4) {
                target[0] = source[2]; target[1] = source[1]; target[2] = source[0];
                target[3] = alpha ? source[3] : 255;
            }
        }
        return image;
    }
    if (path.endsWith(".dds", Qt::CaseInsensitive)) {
        if (size < 128 || std::memcmp(bytes, "DDS ", 4) || le32(4) != 124) return {};
        const int height = int(le32(12)), width = int(le32(16));
        if (!width || !height) return {};
        const uint32_t pfFlags = le32(80);
        if ((pfFlags & 4) && !std::memcmp(bytes + 84, "DXT1", 4)) {
            const size_t bxCount = (size_t(width) + 3) / 4, byCount = (size_t(height) + 3) / 4;
            if (128 + bxCount * byCount * 8 > size) return {};
            auto rgb565 = [](uint16_t c, uint8_t out[4]) {
                const uint8_t r = uint8_t((c >> 11) & 0x1f), g = uint8_t((c >> 5) & 0x3f), b = uint8_t(c & 0x1f);
                out[0] = uint8_t((r << 3) | (r >> 2));
                out[1] = uint8_t((g << 2) | (g >> 4));
                out[2] = uint8_t((b << 3) | (b >> 2));
                out[3] = 255;
            };
            QImage image(width, height, QImage::Format_RGBA8888);
            const uint8_t* block = bytes + 128;
            for (size_t by = 0; by < byCount; ++by) {
                for (size_t bx = 0; bx < bxCount; ++bx, block += 8) {
                    const uint16_t c0 = qFromLittleEndian<uint16_t>(block);
                    const uint16_t c1 = qFromLittleEndian<uint16_t>(block + 2);
                    const uint32_t indices = qFromLittleEndian<uint32_t>(block + 4);
                    uint8_t pal[4][4];
                    rgb565(c0, pal[0]);
                    rgb565(c1, pal[1]);
                    if (c0 > c1) {
                        for (int ch = 0; ch < 3; ++ch) {
                            pal[2][ch] = uint8_t((2 * pal[0][ch] + pal[1][ch]) / 3);
                            pal[3][ch] = uint8_t((pal[0][ch] + 2 * pal[1][ch]) / 3);
                        }
                        pal[2][3] = pal[3][3] = 255;
                    } else {
                        for (int ch = 0; ch < 3; ++ch) pal[2][ch] = uint8_t((pal[0][ch] + pal[1][ch]) / 2);
                        pal[2][3] = 255;
                        pal[3][0] = pal[3][1] = pal[3][2] = pal[3][3] = 0;
                    }
                    for (int dy = 0; dy < 4 && int(by * 4) + dy < height; ++dy) {
                        uint8_t* target = image.scanLine(int(by * 4) + dy) + bx * 16;
                        for (int dx = 0; dx < 4 && int(bx * 4) + dx < width; ++dx, target += 4)
                            std::memcpy(target, pal[(indices >> (2 * (dy * 4 + dx))) & 3], 4);
                    }
                }
            }
            return image;
        }
        if (pfFlags & 4 || le32(88) != 32 || le32(92) != 0xff0000 || le32(96) != 0xff00 || le32(100) != 0xff ||
            128 + size_t(width) * height * 4 > size) return {};   // uncompressed BGRA only
        const bool alpha = pfFlags & 1;
        QImage image(width, height, QImage::Format_RGBA8888);
        for (int y = 0; y < height; ++y) {
            const uint8_t* source = bytes + 128 + size_t(y) * width * 4;
            uint8_t* target = image.scanLine(y);
            for (int x = 0; x < width; ++x, source += 4, target += 4) {
                target[0] = source[2]; target[1] = source[1]; target[2] = source[0];
                target[3] = alpha ? source[3] : 255;
            }
        }
        return image;
    }
    return QImage(path).convertToFormat(QImage::Format_RGBA8888);
}
