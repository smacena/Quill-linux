// Codificações do menu Formatar (nomes do Notepad++ ligados aos nomes do iconv).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Encodings.h"

const std::vector<EncodingChoice>& encodingChoices() {
    static const std::vector<EncodingChoice> list = {
        // Windows (páginas de código ANSI)
        {"IDM_FORMAT_WIN_1250", "Windows-1250", "WINDOWS-1250", false},
        {"IDM_FORMAT_WIN_1251", "Windows-1251", "WINDOWS-1251", false},
        {"IDM_FORMAT_WIN_1252", "Windows-1252", "WINDOWS-1252", false},
        {"IDM_FORMAT_WIN_1253", "Windows-1253", "WINDOWS-1253", false},
        {"IDM_FORMAT_WIN_1254", "Windows-1254", "WINDOWS-1254", false},
        {"IDM_FORMAT_WIN_1255", "Windows-1255", "WINDOWS-1255", false},
        {"IDM_FORMAT_WIN_1256", "Windows-1256", "WINDOWS-1256", false},
        {"IDM_FORMAT_WIN_1257", "Windows-1257", "WINDOWS-1257", false},
        {"IDM_FORMAT_WIN_1258", "Windows-1258", "WINDOWS-1258", false},
        // ISO 8859
        {"IDM_FORMAT_ISO_8859_1", "ISO 8859-1", "ISO-8859-1", false},
        {"IDM_FORMAT_ISO_8859_2", "ISO 8859-2", "ISO-8859-2", false},
        {"IDM_FORMAT_ISO_8859_3", "ISO 8859-3", "ISO-8859-3", false},
        {"IDM_FORMAT_ISO_8859_4", "ISO 8859-4", "ISO-8859-4", false},
        {"IDM_FORMAT_ISO_8859_5", "ISO 8859-5", "ISO-8859-5", false},
        {"IDM_FORMAT_ISO_8859_6", "ISO 8859-6", "ISO-8859-6", false},
        {"IDM_FORMAT_ISO_8859_7", "ISO 8859-7", "ISO-8859-7", false},
        {"IDM_FORMAT_ISO_8859_8", "ISO 8859-8", "ISO-8859-8", false},
        {"IDM_FORMAT_ISO_8859_9", "ISO 8859-9", "ISO-8859-9", false},
        {"IDM_FORMAT_ISO_8859_10", "ISO 8859-10", "ISO-8859-10", false},
        {"IDM_FORMAT_ISO_8859_11", "ISO 8859-11", "ISO-8859-11", false},
        {"IDM_FORMAT_ISO_8859_13", "ISO 8859-13", "ISO-8859-13", false},
        {"IDM_FORMAT_ISO_8859_14", "ISO 8859-14", "ISO-8859-14", false},
        {"IDM_FORMAT_ISO_8859_15", "ISO 8859-15", "ISO-8859-15", false},
        {"IDM_FORMAT_ISO_8859_16", "ISO 8859-16", "ISO-8859-16", false},
        // DOS (OEM)
        {"IDM_FORMAT_DOS_437", "OEM 437", "CP437", false},
        {"IDM_FORMAT_DOS_720", "OEM 720", "CP720", false},
        {"IDM_FORMAT_DOS_737", "OEM 737", "CP737", false},
        {"IDM_FORMAT_DOS_775", "OEM 775", "CP775", false},
        {"IDM_FORMAT_DOS_850", "OEM 850", "CP850", false},
        {"IDM_FORMAT_DOS_852", "OEM 852", "CP852", false},
        {"IDM_FORMAT_DOS_855", "OEM 855", "CP855", false},
        {"IDM_FORMAT_DOS_857", "OEM 857", "CP857", false},
        {"IDM_FORMAT_DOS_858", "OEM 858", "CP858", false},
        {"IDM_FORMAT_DOS_860", "OEM 860", "CP860", false},
        {"IDM_FORMAT_DOS_861", "OEM 861", "CP861", false},
        {"IDM_FORMAT_DOS_862", "OEM 862", "CP862", false},
        {"IDM_FORMAT_DOS_863", "OEM 863", "CP863", false},
        {"IDM_FORMAT_DOS_865", "OEM 865", "CP865", false},
        {"IDM_FORMAT_DOS_866", "OEM 866", "CP866", false},
        {"IDM_FORMAT_DOS_869", "OEM 869", "CP869", false},
        // Asiáticas e cirílicas
        {"IDM_FORMAT_BIG5", "Big5", "BIG5", false},
        {"IDM_FORMAT_GB2312", "GB2312", "GB2312", false},
        {"IDM_FORMAT_SHIFT_JIS", "Shift_JIS", "SHIFT_JIS", false},
        {"IDM_FORMAT_EUC_KR", "EUC-KR", "EUC-KR", false},
        {"IDM_FORMAT_KOREAN_WIN", "Windows-949", "CP949", false},
        {"IDM_FORMAT_TIS_620", "TIS-620", "TIS-620", false},
        {"IDM_FORMAT_KOI8R_CYRILLIC", "KOI8-R", "KOI8-R", false},
        {"IDM_FORMAT_KOI8U_CYRILLIC", "KOI8-U", "KOI8-U", false},
        {"IDM_FORMAT_MAC_CYRILLIC", "x-mac-cyrillic", "MACCYRILLIC", false},
        // Unicode e ANSI
        {"IDM_FORMAT_UTF_8", "UTF-8", "UTF-8", false},
        {"IDM_FORMAT_AS_UTF_8", "UTF-8 BOM", "UTF-8", true},
        {"IDM_FORMAT_UTF_16LE", "UTF-16 LE BOM", "UTF-16LE", true},
        {"IDM_FORMAT_UTF_16BE", "UTF-16 BE BOM", "UTF-16BE", true},
        {"IDM_FORMAT_ANSI", "ANSI", "WINDOWS-1252", false},
    };
    return list;
}

const std::vector<EncodingChoice>& convertChoices() {
    static const std::vector<EncodingChoice> list = {
        {"IDM_FORMAT_CONV2_UTF_8", "UTF-8", "UTF-8", false},
        {"IDM_FORMAT_CONV2_AS_UTF_8", "UTF-8 BOM", "UTF-8", true},
        {"IDM_FORMAT_CONV2_UTF_16LE", "UTF-16 LE BOM", "UTF-16LE", true},
        {"IDM_FORMAT_CONV2_UTF_16BE", "UTF-16 BE BOM", "UTF-16BE", true},
        {"IDM_FORMAT_CONV2_ANSI", "ANSI", "WINDOWS-1252", false},
    };
    return list;
}
