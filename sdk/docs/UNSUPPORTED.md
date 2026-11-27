# Mensagens ainda não suportadas

> Gerado por `sdk/tools/make_docs.py`. Não edite à mão.

Regra para plugins: uma mensagem não suportada devolve `0` ao plugin e o host registra um aviso com o nome da mensagem.
O plugin não recebe erro silencioso: o aviso aparece no log do Quill.

## Resumo

| Status | Quantidade |
|---|---|
| Suportada | 50 |
| Planejada | 71 |
| Depende do toolkit | 21 |
| Somente Windows | 1 |
| Obsoleta | 7 |

## Lista

| Mensagem | Status | Motivo |
|---|---|---|
| `NPPM_SETCURRENTLANGTYPE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETOPENFILENAMES_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_MODELESSDIALOG` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETNBSESSIONFILES` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETSESSIONFILES` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SAVESESSION` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SAVECURRENTSESSION` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_GETOPENFILENAMESSECOND_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_CREATESCINTILLAHANDLE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_GETMENUHANDLE` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_ENCODESCI` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DECODESCI` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_LAUNCHFINDINFILESDLG` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_DMMSHOW` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_DMMHIDE` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_DMMUPDATEDISPINFO` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_DMMREGASDCKDLG` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_LOADSESSION` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DMMVIEWOTHERTAB` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_SETMENUITEMCHECK` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_ADDTOOLBARICON_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_GETWINDOWSVERSION` | Somente Windows | Usa conceito exclusivo do Windows (versão, plataforma). Sem equivalente no Linux. |
| `NPPM_DMMGETPLUGINHWNDBYNAME` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_MSGTOPLUGIN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_MENUCOMMAND` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_TRIGGERTABBARCONTEXTMENU` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_RELOADBUFFERID` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETBUFFERLANGTYPE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SETBUFFERLANGTYPE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_HIDETOOLBAR` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_ISTOOLBARHIDDEN` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETSHORTCUTBYCMDID` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DOOPEN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SAVECURRENTFILEAS` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ALLOCATESUPPORTED_DEPRECATED` | Obsoleta | Marcada como obsoleta no Notepad++. Não será implementada no Quill. |
| `NPPM_ALLOCATECMDID` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ALLOCATEMARKER` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETLANGUAGENAME` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETLANGUAGEDESC` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SHOWDOCLIST` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ISDOCLISTSHOWN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETAPPDATAPLUGINSALLOWED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DOCLISTDISABLEEXTCOLUMN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DOCLISTDISABLEPATHCOLUMN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SETSMOOTHFONT` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SETEDITORBORDEREDGE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SAVEFILE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DISABLEAUTOUPDATE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_REMOVESHORTCUTBYCMDID` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETPLUGINHOMEPATH` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETSETTINGSONCLOUDPATH` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SETLINENUMBERWIDTHMODE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETLINENUMBERWIDTHMODE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ADDTOOLBARICON_FORDARKMODE` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETEXTERNALLEXERAUTOINDENTMODE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_SETEXTERNALLEXERAUTOINDENTMODE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ISAUTOINDENTON` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETCURRENTMACROSTATUS` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ISDARKMODEENABLED` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETDARKMODECOLORS` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETCURRENTCMDLINE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_CREATELEXER` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETBOOKMARKID` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_DARKMODESUBCLASSANDTHEME` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_ALLOCATEINDICATOR` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETTABCOLORID` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_SETUNTITLEDNAME` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETNATIVELANGFILENAME` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_ADDSCNMODIFIEDFLAGS` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETTOOLBARICONSETCHOICE` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPM_GETNPPSETTINGSDIRPATH` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETNAMEPART` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETEXTPART` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETCURRENTWORD` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETNPPFULLFILEPATH` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETFILENAMEATCURSOR` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPM_GETCURRENTLINESTR` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_TBMODIFICATION` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_WORDSTYLESUPDATED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_SHORTCUTREMAPPED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILELOADFAILED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_SNAPSHOTDIRTYFILELOADED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_CANCELSHUTDOWN` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILEBEFORERENAME` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILERENAMECANCEL` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILERENAMED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILEBEFOREDELETE` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILEDELETEFAILED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_FILEDELETED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_DARKMODECHANGED` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
| `NPPN_CMDLINEPLUGINMSG` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_EXTERNALLEXERBUFFER` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_GLOBALMODIFIED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_NATIVELANGCHANGED` | Planejada | Ainda não implementada. Entra na fase F7 do plano (plugins). |
| `NPPN_TOOLBARICONSETCHANGED` | Depende do toolkit | Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente. |
