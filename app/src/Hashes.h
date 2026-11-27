// CRC-16 (ISO 3309, polinômio 0x1021, valor inicial 0xFFFF, como o Crc16.h do Notepad++) e HMAC.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>

namespace Hashes {

inline unsigned short crc16(const QByteArray& data, unsigned short polynom = 0x1021, unsigned short initial = 0xFFFF) {
    unsigned short fcs = initial;
    for (unsigned char byte : data) {
        unsigned short d = static_cast<unsigned short>(byte << 8);
        for (int k = 0; k < 8; ++k) {
            fcs = ((fcs ^ d) & 0x8000) ? static_cast<unsigned short>((fcs << 1) ^ polynom) : static_cast<unsigned short>(fcs << 1);
            d = static_cast<unsigned short>(d << 1);
        }
    }
    return fcs;
}

inline QByteArray hmac(QCryptographicHash::Algorithm algorithm, const QByteArray& key, const QByteArray& message) {
    return QMessageAuthenticationCode::hash(message, key, algorithm).toHex();
}

}  // namespace Hashes
