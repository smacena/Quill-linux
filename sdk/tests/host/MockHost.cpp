// Host de teste do SDK do Quill para Linux.
//
// Carrega um plugin como o Quill faria e confere o contrato da API:
// versão do SDK, exports obrigatórios, nome, menu, comando e notificação.
// Não é o aplicativo. Serve para validar o SDK no CI, antes do host real existir.
//
// Uso:
//   quill_host_test <plugin.so>                  carrega e valida o plugin
//   quill_host_test --expect-refusal <plugin.so> espera que o plugin seja recusado
//   quill_host_test --utf-selftest               testa as conversões UTF-8/UTF-32
//
// Códigos de saída: 0 = sucesso, 1 = erro, 2 = plugin recusado.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <dlfcn.h>

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "QuillPluginKit.h"

namespace {

std::vector<UINT> g_sent;   // mensagens que o plugin enviou ao host
int g_scintillaCalls = 0;
int g_messageBoxCalls = 0;   // caixas de mensagem pedidas pelo plugin

using ApiVersionFn = int (*)();
using SetInfoFn = void (*)(NppData);
using GetNameFn = const wchar_t* (*)();
using GetFuncsFn = FuncItem* (*)(int*);
using BeNotifiedFn = void (*)(SCNotification*);
using MessageProcFn = LRESULT (*)(UINT, WPARAM, LPARAM);
using IsUnicodeFn = BOOL (*)();

template <typename Fn>
Fn load(void* lib, const char* name)
{
    return reinterpret_cast<Fn>(dlsym(lib, name));
}

int fail(const char* what)
{
    std::fprintf(stderr, "[host] FALHA: %s\n", what);
    return 1;
}

int refuse(void* lib, bool expectRefusal, const std::string& reason)
{
    std::printf("[host] plugin recusado: %s\n", reason.c_str());
    dlclose(lib);
    return expectRefusal ? 0 : 2;
}

int utfSelfTest()
{
    // "é€😀 abc" tem 7 caracteres Unicode.
    const std::string text = u8"é€😀 abc";
    const std::wstring wide = quill::utf8_to_wide(text);
    if (wide.size() != 7) return fail("utf8_to_wide: tamanho inesperado");
    if (quill::wide_to_utf8(wide) != text) return fail("ida e volta UTF-8/UTF-32 diferente");
    if (quill::utf8_to_wide("\xFF") != L"�") return fail("byte inválido deveria virar U+FFFD");
    if (quill::utf8_to_wide("\xC3") != L"�") return fail("sequência truncada deveria virar U+FFFD");

    wchar_t buffer[4];
    const std::size_t copied = quill::copy_wide(buffer, 4, L"abcdef");
    if (copied != 3 || std::wcscmp(buffer, L"abc") != 0) return fail("copy_wide não truncou corretamente");

    std::printf("[host] conversões UTF-8/UTF-32: OK\n");
    return 0;
}

}  // namespace

// O host mostra a caixa de mensagem. No teste, só imprime e conta.
extern "C" QUILL_EXPORT int quill_host_message_box(HWND, const wchar_t* text, const wchar_t* caption, UINT)
{
    ++g_messageBoxCalls;
    std::printf("[host] caixa de mensagem: [%s] %s\n", quill::wide_to_utf8(caption).c_str(),
                quill::wide_to_utf8(text).c_str());
    return IDOK;
}

// O host exporta esta função. O plugin a usa através de SendMessage.
extern "C" QUILL_EXPORT LRESULT quill_host_send_message(HWND, UINT message, WPARAM, LPARAM lParam)
{
    g_sent.push_back(message);
    if (message == static_cast<UINT>(NPPM_GETCURRENTSCINTILLA)) {
        ++g_scintillaCalls;
        if (lParam != 0) {
            *reinterpret_cast<int*>(lParam) = 0;  // visão principal
        }
        return TRUE;
    }
    // Mensagem ainda não suportada: retorna 0 e avisa. Regra de UNSUPPORTED.md.
    std::fprintf(stderr, "[host] mensagem não suportada: %u\n", message);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--utf-selftest") == 0) {
        return utfSelfTest();
    }

    bool expectRefusal = false;
    const char* path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--expect-refusal") == 0) {
            expectRefusal = true;
        } else {
            path = argv[i];
        }
    }
    if (path == nullptr) {
        std::fprintf(stderr, "uso: quill_host_test [--expect-refusal] <plugin.so>\n");
        return 1;
    }

    void* lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (lib == nullptr) {
        std::fprintf(stderr, "[host] dlopen: %s\n", dlerror());
        return 1;
    }

    // 1. Versão da API: checada antes de qualquer outra chamada.
    auto apiVersion = load<ApiVersionFn>(lib, "quillGetSdkApiVersion");
    if (apiVersion == nullptr) {
        return refuse(lib, expectRefusal, "plugin não exporta quillGetSdkApiVersion");
    }
    const int version = apiVersion();
    if (version != QUILL_SDK_API_VERSION) {
        return refuse(lib, expectRefusal,
                      "versão da API " + std::to_string(version) + ", host espera " +
                          std::to_string(QUILL_SDK_API_VERSION));
    }
    if (expectRefusal) {
        std::fprintf(stderr, "[host] FALHA: plugin com versão correta foi aceito\n");
        dlclose(lib);
        return 1;
    }

    // 2. Exports obrigatórios.
    auto setInfo = load<SetInfoFn>(lib, "setInfo");
    auto getName = load<GetNameFn>(lib, "getName");
    auto getFuncs = load<GetFuncsFn>(lib, "getFuncsArray");
    auto beNotified = load<BeNotifiedFn>(lib, "beNotified");
    auto messageProc = load<MessageProcFn>(lib, "messageProc");
    auto isUnicode = load<IsUnicodeFn>(lib, "isUnicode");
    if (!setInfo || !getName || !getFuncs || !beNotified || !messageProc || !isUnicode) {
        return fail("plugin sem algum export obrigatório");
    }
    if (isUnicode() != TRUE) return fail("isUnicode deveria devolver TRUE");

    // 3. Inicialização com handles falsos (o host de teste não tem janelas).
    NppData data;
    data._nppHandle = reinterpret_cast<HWND>(0x1);
    data._scintillaMainHandle = reinterpret_cast<HWND>(0x2);
    data._scintillaSecondHandle = reinterpret_cast<HWND>(0x3);
    setInfo(data);

    // 4. Nome do plugin.
    const std::string name = quill::wide_to_utf8(getName());
    if (name != "Hello Quill") return fail(("nome inesperado: " + name).c_str());
    std::printf("[host] plugin: %s\n", name.c_str());

    // 5. Menu: um item, com nome e comando.
    int count = 0;
    FuncItem* items = getFuncs(&count);
    if (count != 1 || items == nullptr) return fail("menu deveria ter 1 item");
    const std::string item = quill::wide_to_utf8(items[0]._itemName);
    if (item != "Hello Quill") return fail(("item de menu inesperado: " + item).c_str());
    if (items[0]._pFunc == nullptr) return fail("item de menu sem comando");
    std::printf("[host] menu: \"%s\"\n", item.c_str());

    // 6. Executa o comando do menu. O plugin deve pedir a visão ativa ao host.
    items[0]._pFunc();
    if (g_scintillaCalls != 1) return fail("o comando do menu não chamou o host");
    if (g_messageBoxCalls != 1) return fail("o comando do menu não abriu a caixa de mensagem");

    // 7. Notificação de inicialização. O plugin repete o pedido ao host.
    SCNotification notification{};
    notification.nmhdr.code = NPPN_READY;
    beNotified(&notification);
    if (g_scintillaCalls != 2) return fail("a notificação NPPN_READY não chegou ao plugin");
    if (g_messageBoxCalls != 2) return fail("NPPN_READY não abriu a caixa de mensagem");

    // 8. Mensagem desconhecida: o host deve devolver 0, sem travar.
    if (quill_host_send_message(nullptr, 0xFFFF, 0, 0) != 0) return fail("mensagem desconhecida deveria devolver 0");

    std::printf("[host] mensagens recebidas do plugin: %zu\n", g_sent.size());
    std::printf("[host] OK\n");
    dlclose(lib);
    return 0;
}
