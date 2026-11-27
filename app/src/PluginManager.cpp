// Gerenciador de plugins do Quill: carrega .so do SDK e envia notificações NPPN_.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginManager.h"

#include <dlfcn.h>

#include <cstdio>
#include <filesystem>

#include "PluginInterface.h"
#include "QuillSdkVersion.h"

namespace {

using ApiVersionFn = int (*)();
using SetInfoFn = void (*)(NppData);
using GetNameFn = const wchar_t* (*)();
using GetFuncsFn = FuncItem* (*)(int*);
using BeNotifiedFn = void (*)(SCNotification*);

template <typename Fn>
Fn sym(void* lib, const char* name) {
    return reinterpret_cast<Fn>(dlsym(lib, name));
}

}  // namespace

int PluginManager::loadFrom(const std::string& directory, void* nppHandle, void* mainView, void* secondView) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(directory, ec)) return 0;
    int accepted = 0;
    for (const auto& entry : fs::directory_iterator(directory, ec)) {
        if (entry.path().extension() != ".so") continue;
        void* lib = dlopen(entry.path().c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!lib) continue;

        // Versão da API antes de qualquer outra chamada.
        auto apiVersion = sym<ApiVersionFn>(lib, "quillGetSdkApiVersion");
        if (!apiVersion || apiVersion() != QUILL_SDK_API_VERSION) {
            std::fprintf(stderr, "[plugins] recusado (versão da API): %s\n", entry.path().c_str());
            dlclose(lib);
            continue;
        }
        auto setInfo = sym<SetInfoFn>(lib, "setInfo");
        auto getName = sym<GetNameFn>(lib, "getName");
        auto beNotified = sym<BeNotifiedFn>(lib, "beNotified");
        if (!setInfo || !getName || !beNotified || !sym<GetFuncsFn>(lib, "getFuncsArray")) {
            dlclose(lib);
            continue;
        }
        NppData data;
        data._nppHandle = nppHandle;
        data._scintillaMainHandle = mainView;
        data._scintillaSecondHandle = secondView;
        setInfo(data);

        PluginEntry pe;
        pe.library = lib;
        const wchar_t* name = getName();
        for (const wchar_t* c = name; c && *c; ++c) pe.name.push_back(static_cast<char>(*c));
        pe.beNotified = beNotified;
        auto getFuncs = sym<GetFuncsFn>(lib, "getFuncsArray");
        pe.funcs = getFuncs(&pe.funcCount);
        plugins_.push_back(pe);
        ++accepted;
    }
    return accepted;
}

void PluginManager::notify(unsigned int code, uintptr_t idFrom) {
    for (auto& pe : plugins_) {
        SCNotification n{};
        n.nmhdr.code = code;
        n.nmhdr.idFrom = idFrom;  // ID do buffer (índice da aba), como no Notepad++
        if (pe.beNotified) pe.beNotified(&n);
        ++pe.messageCount;
    }
}

PluginManager::~PluginManager() {
    for (auto& pe : plugins_) {
        if (pe.library) dlclose(pe.library);
    }
}
