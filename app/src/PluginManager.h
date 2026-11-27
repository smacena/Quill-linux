// Gerenciador de plugins do Quill: carrega .so do SDK e envia notificações NPPN_.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct FuncItem;

struct PluginEntry {
    void* library = nullptr;
    std::string name;
    void (*beNotified)(struct SCNotification*) = nullptr;
    unsigned int messageCount = 0;
    FuncItem* funcs = nullptr;   // itens de menu do plugin
    int funcCount = 0;
};

class PluginManager {
public:
    // Carrega todos os .so de uma pasta. Devolve quantos foram aceitos.
    int loadFrom(const std::string& directory, void* nppHandle, void* mainView, void* secondView);
    void notify(unsigned int code, uintptr_t idFrom = 0);
    const std::vector<PluginEntry>& plugins() const { return plugins_; }
    ~PluginManager();

private:
    std::vector<PluginEntry> plugins_;
};
