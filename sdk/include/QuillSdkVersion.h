// Quill SDK para Linux: versão do SDK e da API de plugins.
//
// QUILL_SDK_API_VERSION é um número inteiro. O host compara esse número com o
// que o plugin exporta (quillGetSdkApiVersion) e recusa o plugin se for diferente.
// Aumente o número quando houver mudança incompatível: assinatura, valor de
// mensagem ou comportamento que o plugin depende.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#define QUILL_SDK_VERSION_MAJOR 0
#define QUILL_SDK_VERSION_MINOR 1
#define QUILL_SDK_VERSION_PATCH 1
#define QUILL_SDK_VERSION_STRING "0.1.1"

#define QUILL_SDK_API_VERSION 1
