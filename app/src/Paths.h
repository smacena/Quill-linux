// Pasta de configuração do Quill (~/.config/quill, ou a do modo portátil/nuvem).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QDir>
#include <QString>

inline QString quillConfigDir() {
    const QByteArray custom = qgetenv("QUILL_CONFIG_DIR");  // definida no modo portátil (-settingsDir, doLocalConf.xml) e na nuvem
    return custom.isEmpty() ? QDir::homePath() + QStringLiteral("/.config/quill") : QString::fromLocal8Bit(custom);
}
