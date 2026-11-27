// Leitura e gravação de arquivos: codificação, BOM e fim de linha.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

enum class Eol { Crlf, Lf, Cr };

struct TextFile {
    std::string utf8;        // conteúdo convertido para UTF-8 (fim de linha como no arquivo)
    std::string encoding;    // nome de codificação usado pelo iconv, ex.: "UTF-8", "WINDOWS-1252"
    bool bom = false;        // arquivo tinha BOM (UTF-8, UTF-16LE ou UTF-16BE)
    Eol eol = Eol::Lf;       // fim de linha detectado
};

// Lê um arquivo. Devolve false e preenche `error` se não conseguir.
bool readTextFile(const std::string& path, TextFile& out, std::string& error);

// Lê um arquivo como a codificação dada (nome do iconv), sem detectar. Tira o BOM que combina com ela.
bool readTextFileAs(const std::string& path, const std::string& encoding, TextFile& out, std::string& error);

// Grava um texto (UTF-8, com fim de linha já ajustado) na codificação pedida.
bool writeTextFile(const std::string& path, const TextFile& file, std::string& error);

// Converte entre codificações com iconv.
bool convertEncoding(const std::string& in, const char* from, const char* to, std::string& out);
