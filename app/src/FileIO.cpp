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

namespace {

// Página de código DOS 720 (árabe): o iconv do sistema não a tem. Bytes 0x80 a 0xFF -> Unicode.
const unsigned short kCp720[128] = {0x0080,0x0081,0x00E9,0x00E2,0x0084,0x00E0,0x0086,0x00E7,0x00EA,0x00EB,0x00E8,0x00EF,0x00EE,0x008D,0x008E,0x008F,0x0090,0x0651,0x0652,0x00F4,0x00A4,0x0640,0x00FB,0x00F9,0x0621,0x0622,0x0623,0x0624,0x00A3,0x0625,0x0626,0x0627,0x0628,0x0629,0x062A,0x062B,0x062C,0x062D,0x062E,0x062F,0x0630,0x0631,0x0632,0x0633,0x0634,0x0635,0x00AB,0x00BB,0x2591,0x2592,0x2593,0x2502,0x2524,0x2561,0x2562,0x2556,0x2555,0x2563,0x2551,0x2557,0x255D,0x255C,0x255B,0x2510,0x2514,0x2534,0x252C,0x251C,0x2500,0x253C,0x255E,0x255F,0x255A,0x2554,0x2569,0x2566,0x2560,0x2550,0x256C,0x2567,0x2568,0x2564,0x2565,0x2559,0x2558,0x2552,0x2553,0x256B,0x256A,0x2518,0x250C,0x2588,0x2584,0x258C,0x2590,0x2580,0x0636,0x0637,0x0638,0x0639,0x063A,0x0641,0x00B5,0x0642,0x0643,0x0644,0x0645,0x0646,0x0647,0x0648,0x0649,0x064A,0x2261,0x064B,0x064C,0x064D,0x064E,0x064F,0x0650,0x2248,0x00B0,0x2219,0x00B7,0x221A,0x207F,0x00B2,0x25A0,0x00A0};

void appendUtf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out.push_back(static_cast<char>(cp));
    else if (cp < 0x800) { out.push_back(static_cast<char>(0xC0 | (cp >> 6))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
    else { out.push_back(static_cast<char>(0xE0 | (cp >> 12))); out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
}

std::string cp720ToUtf8(const std::string& in) {
    std::string out;
    for (unsigned char c : in) appendUtf8(out, c < 0x80 ? c : kCp720[c - 0x80]);
    return out;
}

bool utf8ToCp720(const std::string& in, std::string& out) {
    out.clear();
    for (size_t i = 0; i < in.size();) {
        const unsigned char c = static_cast<unsigned char>(in[i]);
        unsigned cp = c;
        size_t n = 1;
        if (c >= 0xE0) { cp = ((c & 0x0Fu) << 12) | ((static_cast<unsigned char>(in[i + 1]) & 0x3Fu) << 6) | (static_cast<unsigned char>(in[i + 2]) & 0x3Fu); n = 3; }
        else if (c >= 0xC0) { cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(in[i + 1]) & 0x3Fu); n = 2; }
        if (i + n > in.size()) return false;
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else {
            bool found = false;
            for (int k = 0; k < 128; ++k) if (kCp720[k] == cp) { out.push_back(static_cast<char>(0x80 + k)); found = true; break; }
            if (!found) return false;
        }
        i += n;
    }
    return true;
}

}  // namespace

bool convertEncoding(const std::string& in, const char* from, const char* to, std::string& out) {
    if (std::string(from) == "CP720") return convertEncoding(cp720ToUtf8(in), "UTF-8", to, out);
    if (std::string(to) == "CP720") {
        std::string utf8;
        return convertEncoding(in, from, "UTF-8", utf8) && utf8ToCp720(utf8, out);
    }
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
        // Como o Notepad++: se a codificação detectada não serve (arquivo binário, bytes inválidos), abre como ANSI em vez de recusar.
        // A conversão de ISO-8859-1 é feita aqui mesmo, byte a byte: vale para qualquer byte e não depende do iconv do sistema.
        out.encoding = "ISO-8859-1";
        out.utf8.clear();
        out.utf8.reserve(body.size() * 2);
        for (const unsigned char c : body) {
            if (c < 0x80) {
                out.utf8.push_back(static_cast<char>(c));
            } else {
                out.utf8.push_back(static_cast<char>(0xC0 | (c >> 6)));
                out.utf8.push_back(static_cast<char>(0x80 | (c & 0x3F)));
            }
        }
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
