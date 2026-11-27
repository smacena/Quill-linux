// MIME Tools para o Quill: Base64, Quoted-printable, URL e SAML.
//
// Port do plugin MIME Tools do Notepad++ (https://github.com/npp-plugins/mimetools),
// Copyright (C) Don HO e colaboradores, GPL-3.0-or-later. Os algoritmos (b64, qp, url, saml, tinflate)
// vêm do original; esta parte adapta o menu e a seleção ao Quill.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstring>
#include <string>
#include <vector>

#include "../common/PluginHelpers.h"
#include "b64.h"
#include "qp.h"
#include "saml.h"
#include "url.h"

namespace {

NppData g_nppData;
constexpr int kCount = 22;
FuncItem g_funcs[kCount];

void convertAsciiToBase64(size_t wrapLength, bool padFlag, bool byLineFlag) {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    size_t bufferLength = (text.size() + 2) / 3 * 4 + 1;
    if (wrapLength > 0) bufferLength += bufferLength / wrapLength;
    // Por linha: o resultado também ganha as quebras de linha, então sobra folga.
    std::vector<char> out(bufferLength * 2 + text.size() + 16, '\0');
    const int len = base64Encode(out.data(), text.c_str(), text.size(), wrapLength, padFlag, byLineFlag);
    if (len < 0) return;
    qp::replaceSelection(view, std::string(out.data(), static_cast<size_t>(len)));
}

void convertBase64ToAscii(bool strictFlag, bool whitespaceReset) {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    std::vector<char> out(text.size() + 1, '\0');
    const int len = base64Decode(out.data(), text.c_str(), text.size(), strictFlag, whitespaceReset);
    if (len < 0) {
        qp::message(g_nppData, "Problem!", "Base64");
        return;
    }
    qp::replaceSelection(view, std::string(out.data(), static_cast<size_t>(len)));
}

void toBase64() { convertAsciiToBase64(0, false, false); }
void toBase64Pad() { convertAsciiToBase64(0, true, false); }
void toBase64Format() { convertAsciiToBase64(64, true, false); }
void toBase64ByLine() { convertAsciiToBase64(0, false, true); }
void fromBase64() { convertBase64ToAscii(false, false); }
void fromBase64Strict() { convertBase64ToAscii(true, false); }
void fromBase64ByLine() { convertBase64ToAscii(false, true); }

void urlEncode(UrlEncodeMethod method, bool byLine) {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    std::vector<char> out(text.size() * 3 + 1, '\0');
    const int len = AsciiToUrl(out.data(), text.c_str(), static_cast<int>(out.size()), method, byLine);
    if (len < 0) return;
    qp::replaceSelection(view, std::string(out.data(), static_cast<size_t>(len)));
}

void urlMin() { urlEncode(UrlEncodeMethod::RFC1738, false); }
void urlMinByLine() { urlEncode(UrlEncodeMethod::RFC1738, true); }
void urlExtended() { urlEncode(UrlEncodeMethod::extended, false); }
void urlExtendedByLine() { urlEncode(UrlEncodeMethod::extended, true); }
void urlFull() { urlEncode(UrlEncodeMethod::full, false); }
void urlFullByLine() { urlEncode(UrlEncodeMethod::full, true); }

void urlDecode() {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    std::vector<char> out(text.size() + 2, '\0');
    const int len = UrlToAscii(out.data(), text.c_str(), static_cast<int>(text.size() + 1));
    if (len <= -1) {
        qp::message(g_nppData, "Encoding Invalid!", "URL Decode");
        return;
    }
    qp::replaceSelection(view, std::string(out.data(), static_cast<size_t>(len)));
}

void quotedPrintable(bool decode) {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    QuotedPrintable converter;
    char* result = decode ? converter.decode(text.c_str()) : converter.encode(text.c_str());
    if (!result) {
        if (decode) qp::message(g_nppData, "It's not a valid Quoted-printable text", "Quoted-printable decode error");
        else qp::message(g_nppData, "Problem!", "Quoted-printable encoding");
        return;
    }
    qp::replaceSelection(view, std::string(result));
}

void toQuotedPrintable() { quotedPrintable(false); }
void fromQuotedPrintable() { quotedPrintable(true); }

void samlDecodeSelection() {
    HWND view = qp::currentView(g_nppData);
    if (qp::sci(view, SCI_GETSELECTIONS) > 1) return;
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    std::vector<char> out(SAML_MESSAGE_MAX_SIZE, '\0');
    const int len = samlDecode(out.data(), text.c_str(), static_cast<int>(text.size() + 1));
    switch (len) {
        case 0: qp::message(g_nppData, "SAML Decode returned zero size.", "SAML Decode"); break;
        case SAML_DECODE_ERROR_URLDECODE: qp::message(g_nppData, "Could not URL Decode text.", "SAML Decode"); break;
        case SAML_DECODE_ERROR_BASE64DECODE:
            qp::message(g_nppData, "Could not BASE64 Decode text after URL Decoding.", "SAML Decode");
            break;
        case SAML_DECODE_ERROR_INFLATE:
            qp::message(g_nppData, "Could not inflate text after BASE64 Decoding.", "SAML Decode");
            break;
        default: qp::replaceSelection(view, std::string(out.data(), static_cast<size_t>(len)));
    }
}

void about() {
    qp::message(g_nppData,
                "MIME Tools 3.2\nBase64, Quoted-printable, URL e SAML.\n\nPort do plugin do Notepad++ (Don HO), GPL-3.0-or-later.",
                "MIME Tools");
}


FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"Base64 Encode", toBase64},
            {L"Base64 Encode with padding", toBase64Pad},
            {L"Base64 Encode with Unix EOL", toBase64Format},
            {L"Base64 Encode by line", toBase64ByLine},
            {L"Base64 Decode", fromBase64},
            {L"Base64 Decode strict", fromBase64Strict},
            {L"Base64 Decode by line", fromBase64ByLine},
            {L"-SEPARATOR-", nullptr},
            {L"Quoted-printable Encode", toQuotedPrintable},
            {L"Quoted-printable Decode", fromQuotedPrintable},
            {L"-SEPARATOR-", nullptr},
            {L"URL Encode (RFC1738)", urlMin},
            {L"URL Encode (RFC1738) by line", urlMinByLine},
            {L"URL Encode (Extended)", urlExtended},
            {L"URL Encode (Extended) by line", urlExtendedByLine},
            {L"URL Encode (Full)", urlFull},
            {L"URL Encode (Full) by line", urlFullByLine},
            {L"URL Decode", urlDecode},
            {L"-SEPARATOR-", nullptr},
            {L"SAML Decode", samlDecodeSelection},
            {L"-SEPARATOR-", nullptr},
            {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"MIME Tools", kCount, funcs)
