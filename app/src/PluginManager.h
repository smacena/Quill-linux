// Gerenciador de plugins do Quill: carrega .so do SDK e envia notificações NPPN_.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <vector>

struct FuncItem;

struct PluginEntry {
    void* library = nullptr;
    std::string name;
    std::string file;  // nome do arquivo .so: o mesmo plugin não é carregado duas vezes
    void (*beNotified)(struct SCNotification*) = nullptr;
    unsigned int messageCount = 0;
    FuncItem* funcs = nullptr;   // itens de menu do plugin
    int funcCount = 0;
    intptr_t (*messageProc)(unsigned int, uintptr_t, intptr_t) = nullptr;  // mensagens entre plugins
};

class PluginManager {
public:
    // Carrega todos os .so de uma pasta. Devolve quantos foram aceitos.
    int loadFrom(const std::string& directory, void* nppHandle, void* mainView, void* secondView);
    void notify(unsigned int code, uintptr_t idFrom = 0);
    // SCN_*: repassa a notificação do Scintilla (mesmo formato do SCNotification) ao beNotified de cada plugin.
    void notifyScintilla(const void* notification, void* hwndFrom);
    // Entrega uma mensagem ao plugin de nome `dest` (messageProc dele). Sem plugin ou sem messageProc: 0.
    intptr_t relay(const std::string& dest, unsigned int msg, uintptr_t wParam, intptr_t lParam);
    const std::vector<PluginEntry>& plugins() const { return plugins_; }
    // Arquivos .so que o usuário desativou: não são carregados.
    void setDisabled(const std::set<std::string>& files) { disabled_ = files; }
    ~PluginManager();

private:
    std::vector<PluginEntry> plugins_;
    std::set<std::string> disabled_;
};
