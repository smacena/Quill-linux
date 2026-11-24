// Quill SDK para Linux: funções auxiliares para plugins em C++17.
//
// Só cabeçalho. Use junto com PluginInterface.h.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "PluginInterface.h"
#include "QuillSdkVersion.h"

// Declara a função que o host consulta antes de carregar o plugin.
// Coloque uma vez, no nível do arquivo, em todo plugin do Quill:
//
//     QUILL_DECLARE_API_VERSION()
#define QUILL_DECLARE_API_VERSION() \
    extern "C" QUILL_EXPORT int quillGetSdkApiVersion() { return QUILL_SDK_API_VERSION; }

namespace quill {

// Converte UTF-8 para wchar_t em UTF-32. Bytes inválidos viram U+FFFD.
inline std::wstring utf8_to_wide(std::string_view in)
{
    std::wstring out;
    out.reserve(in.size());
    const std::size_t n = in.size();
    std::size_t i = 0;
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(in[i]);
        std::uint32_t cp = 0;
        std::size_t extra = 0;
        if (c < 0x80) {
            cp = c;
        } else if ((c >> 5) == 0x6) {
            cp = c & 0x1F;
            extra = 1;
        } else if ((c >> 4) == 0xE) {
            cp = c & 0x0F;
            extra = 2;
        } else if ((c >> 3) == 0x1E) {
            cp = c & 0x07;
            extra = 3;
        } else {
            out.push_back(0xFFFD);
            ++i;
            continue;
        }
        if (i + extra >= n && extra > 0) {
            out.push_back(0xFFFD);
            break;
        }
        bool valid = true;
        for (std::size_t k = 1; k <= extra; ++k) {
            const unsigned char b = static_cast<unsigned char>(in[i + k]);
            if ((b & 0xC0) != 0x80) {
                valid = false;
                i += k;
                break;
            }
            cp = (cp << 6) | (b & 0x3F);
        }
        if (!valid) {
            out.push_back(0xFFFD);
            continue;
        }
        const bool overlong = (extra == 1 && cp < 0x80) || (extra == 2 && cp < 0x800) ||
                              (extra == 3 && cp < 0x10000);
        const bool surrogate = cp >= 0xD800 && cp <= 0xDFFF;
        if (overlong || surrogate || cp > 0x10FFFF) {
            out.push_back(0xFFFD);
        } else {
            out.push_back(static_cast<wchar_t>(cp));
        }
        i += extra + 1;
    }
    return out;
}

// Converte wchar_t (UTF-32) para UTF-8. Valores inválidos viram U+FFFD.
inline std::string wide_to_utf8(std::wstring_view in)
{
    std::string out;
    out.reserve(in.size());
    for (wchar_t wc : in) {
        std::uint32_t cp = static_cast<std::uint32_t>(wc);
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
            cp = 0xFFFD;
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

// Copia um texto para um buffer de wchar_t com capacidade fixa, sempre com '\0'.
// Devolve quantos caracteres foram copiados, sem contar o '\0'.
inline std::size_t copy_wide(wchar_t* dst, std::size_t capacity, std::wstring_view src)
{
    if (dst == nullptr || capacity == 0) {
        return 0;
    }
    const std::size_t n = std::min(src.size(), capacity - 1);
    std::copy_n(src.data(), n, dst);
    dst[n] = L'\0';
    return n;
}

// Devolve o handle do editor ativo (visão principal ou secundária).
inline HWND current_scintilla(const NppData& data)
{
    int view = 0;
    ::SendMessage(data._nppHandle, NPPM_GETCURRENTSCINTILLA, 0, reinterpret_cast<LPARAM>(&view));
    return view == 0 ? data._scintillaMainHandle : data._scintillaSecondHandle;
}

}  // namespace quill
