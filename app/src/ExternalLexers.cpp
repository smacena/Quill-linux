// Lexers externos.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ExternalLexers.h"

#include <QDir>

#include <dlfcn.h>

#include <algorithm>
#include <filesystem>
#include <map>

namespace ExternalLexers {

namespace {

using CreateFn = void* (*)(const char*);
using CountFn = int (*)();
using NameFn = void (*)(unsigned int, char*, int);

struct Entry {
    CreateFn create;
};

std::map<std::string, Entry>& registry() {
    static std::map<std::string, Entry> r;
    return r;
}

}  // namespace

std::string userDirectory() { return (QDir::homePath() + QStringLiteral("/.local/share/quill/lexers")).toStdString(); }

int loadFrom(const std::string& directory) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(directory, ec)) return 0;
    int found = 0;
    for (const auto& entry : fs::directory_iterator(directory, ec)) {
        if (entry.path().extension() != ".so") continue;
        void* lib = dlopen(entry.path().c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!lib) continue;
        auto count = reinterpret_cast<CountFn>(dlsym(lib, "GetLexerCount"));
        auto name = reinterpret_cast<NameFn>(dlsym(lib, "GetLexerName"));
        auto create = reinterpret_cast<CreateFn>(dlsym(lib, "CreateLexer"));
        if (!count || !name || !create) {
            dlclose(lib);
            continue;
        }
        for (int i = 0; i < count(); ++i) {
            char buffer[128] = {};
            name(static_cast<unsigned>(i), buffer, sizeof buffer);
            if (buffer[0] && !registry().count(buffer)) {
                registry()[buffer] = {create};
                ++found;
            }
        }
    }
    return found;
}

std::vector<std::string> names() {
    std::vector<std::string> out;
    for (const auto& [name, entry] : registry()) { (void)entry; out.push_back(name); }
    return out;
}

void* create(const std::string& name) {
    const auto it = registry().find(name);
    return it == registry().end() ? nullptr : it->second.create(name.c_str());
}

}  // namespace ExternalLexers
