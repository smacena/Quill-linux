# Mensagens ainda não suportadas

> Gerado por `sdk/tools/make_docs.py`. Não edite à mão.

Regra para plugins: uma mensagem não suportada devolve `0` ao plugin e o host registra um aviso com o nome da mensagem.
O plugin não recebe erro silencioso: o aviso aparece no log do Quill.

## Resumo

| Status | Quantidade |
|---|---|
| Suportada | 139 |
| Planejada | 7 |
| Depende do toolkit | 2 |
| Somente Windows | 0 |
| Obsoleta | 2 |

## Lista

| Mensagem | Status | Motivo |
|---|---|---|
| `NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_ALLOCATESUPPORTED_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPN_TBMODIFICATION` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_WORDSTYLESUPDATED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_SHORTCUTREMAPPED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_SNAPSHOTDIRTYFILELOADED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_DARKMODECHANGED` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPN_CMDLINEPLUGINMSG` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_EXTERNALLEXERBUFFER` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_NATIVELANGCHANGED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_TOOLBARICONSETCHANGED` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
