// Leitura e gravação de arquivos: codificação, BOM e fim de linha.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "FileIO.h"

#include <uchardet.h>
#include <iconv.h>

#include <cctype>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <vector>

namespace {

std::string readAll(const std::string& path, bool& ok) {
    std::ifstream in(path, std::ios::binary);
    ok = static_cast<bool>(in);
    if (!ok) return {};
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// Detecta o fim de linha pelo que aparece com mais frequência.
Eol detectEol(const std::string& text) {
    std::size_t crlf = 0, lf = 0, cr = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') {
                ++crlf;
                ++i;
            } else {
                ++cr;
            }
        } else if (text[i] == '\n') {
            ++lf;
        }
    }
    if (crlf == 0 && lf == 0 && cr == 0) return Eol::Lf;  // arquivo sem quebras: padrão LF
    if (crlf >= lf && crlf >= cr) return Eol::Crlf;
    if (lf >= cr) return Eol::Lf;
    return Eol::Cr;
}

bool isValidUtf8(const std::string& bytes) {
    std::string ignored;
    return convertEncoding(bytes, "UTF-8", "UTF-32", ignored);
}

// Nome de codificação do uchardet para o iconv.
std::string iconvNameFor(const std::string& detected) {
    if (detected.empty()) return "WINDOWS-1252";
    std::string up;
    for (char c : detected) up.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    if (up == "ASCII" || up == "UTF-8") return "UTF-8";
    if (up == "WINDOWS-1252" || up == "ISO-8859-1") return "WINDOWS-1252";
    return up;
}

}  // namespace

bool convertEncoding(const std::string& in, const char* from, const char* to, std::string& out) {
    iconv_t cd = iconv_open(to, from);
    if (cd == reinterpret_cast<iconv_t>(-1)) return false;
    out.clear();
    char* inptr = const_cast<char*>(in.data());
    std::size_t inleft = in.size();
    char chunk[4096];
    while (inleft > 0) {
        char* outptr = chunk;
        std::size_t outleft = sizeof chunk;
        std::size_t r = iconv(cd, &inptr, &inleft, &outptr, &outleft);
        out.append(chunk, sizeof chunk - outleft);
        if (r == static_cast<std::size_t>(-1) && errno != E2BIG) {
            iconv_close(cd);
            return false;
        }
    }
    iconv_close(cd);
    return true;
}

bool readTextFile(const std::string& path, TextFile& out, std::string& error) {
    bool ok = false;
    const std::string raw = readAll(path, ok);
    if (!ok) {
        error = "Não foi possível abrir o arquivo.";
        return false;
    }

    // BOM primeiro: ele decide a codificação.
    std::string body;
    if (raw.size() >= 3 && raw.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        out.encoding = "UTF-8";
        out.bom = true;
        body = raw.substr(3);
    } else if (raw.size() >= 2 && raw.compare(0, 2, "\xFF\xFE") == 0) {
        out.encoding = "UTF-16LE";
        out.bom = true;
        body = raw.substr(2);
    } else if (raw.size() >= 2 && raw.compare(0, 2, "\xFE\xFF") == 0) {
        out.encoding = "UTF-16BE";
        out.bom = true;
        body = raw.substr(2);
    } else {
        out.bom = false;
        body = raw;
        if (isValidUtf8(body)) {
            out.encoding = "UTF-8";
        } else {
            uchardet_t det = uchardet_new();
            uchardet_handle_data(det, body.data(), body.size());
            uchardet_data_end(det);
            const char* charset = uchardet_get_charset(det);
            out.encoding = iconvNameFor(charset ? charset : "");
            uchardet_delete(det);
        }
    }

    if (!convertEncoding(body, out.encoding.c_str(), "UTF-8", out.utf8)) {
        error = "Codificação não suportada: " + out.encoding;
        return false;
    }
    out.eol = detectEol(out.utf8);
    return true;
}

bool readTextFileAs(const std::string& path, const std::string& encoding, TextFile& out, std::string& error) {
    bool ok = false;
    const std::string raw = readAll(path, ok);
    if (!ok) {
        error = "Não foi possível abrir o arquivo.";
        return false;
    }
    std::string body = raw;
    out.bom = false;
    if (encoding == "UTF-8" && raw.size() >= 3 && raw.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        out.bom = true;
        body = raw.substr(3);
    } else if (encoding == "UTF-16LE" && raw.size() >= 2 && raw.compare(0, 2, "\xFF\xFE") == 0) {
        out.bom = true;
        body = raw.substr(2);
    } else if (encoding == "UTF-16BE" && raw.size() >= 2 && raw.compare(0, 2, "\xFE\xFF") == 0) {
        out.bom = true;
        body = raw.substr(2);
    }
    out.encoding = encoding;
    if (!convertEncoding(body, encoding.c_str(), "UTF-8", out.utf8)) {
        error = "Codificação não suportada: " + encoding;
        return false;
    }
    out.eol = detectEol(out.utf8);
    return true;
}

bool writeTextFile(const std::string& path, const TextFile& file, std::string& error) {
    // O texto do editor usa LF ou CRLF/CR conforme o fim de linha escolhido.
    std::string text = file.utf8;
    std::string normalized;
    normalized.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
            normalized += (file.eol == Eol::Cr) ? "\r" : (file.eol == Eol::Crlf ? "\r\n" : "\n");
        } else if (text[i] == '\n') {
            normalized += (file.eol == Eol::Cr) ? "\r" : (file.eol == Eol::Crlf ? "\r\n" : "\n");
        } else {
            normalized.push_back(text[i]);
        }
    }

    std::string encoded;
    if (!convertEncoding(normalized, "UTF-8", file.encoding.c_str(), encoded)) {
        error = "Não foi possível gravar na codificação " + file.encoding + ".";
        return false;
    }
    std::string out;
    if (file.bom) {
        if (file.encoding == "UTF-8") out = "\xEF\xBB\xBF";
        else if (file.encoding == "UTF-16LE") out = "\xFF\xFE";
        else if (file.encoding == "UTF-16BE") out = "\xFE\xFF";
    }
    out += encoded;

    std::ofstream of(path, std::ios::binary | std::ios::trunc);
    if (!of) {
        error = "Não foi possível gravar o arquivo.";
        return false;
    }
    of.write(out.data(), static_cast<std::streamsize>(out.size()));
    return static_cast<bool>(of);
}
