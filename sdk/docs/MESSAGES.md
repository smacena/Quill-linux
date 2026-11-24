# Mensagens da API de plugins

> Gerado por `sdk/tools/make_docs.py` a partir de `sdk/include/Notepad_plus_msgs.h`.
> Não edite à mão. As descrições são os comentários do header, que vêm do Notepad++.

Para cada mensagem: assinatura (primeira linha do comentário), descrição, status no Quill para Linux e um exemplo de uso.
O exemplo é mecânico e mostra a chamada. Para um exemplo completo, veja `sdk/examples/hello/HelloPlugin.cpp`.

## Mensagens do plugin para o Notepad++ (`NPPM_`)

### `NPPM_GETCURRENTSCINTILLA`

- **Status:** Suportada
- **Assinatura:** `BOOL NPPM_GETCURRENTSCINTILLA(0, int* iScintillaView)`

Get current Scintilla view.
wParam: 0 (not used)
lParam[out]: iScintillaView could be 0 (Main View) or 1 (Sub View)
return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTSCINTILLA, wParam, lParam);
```

### `NPPM_GETCURRENTLANGTYPE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETCURRENTLANGTYPE(0, int* langType)`

Get the programming language type from the current used document.
wParam: 0 (not used)
lParam[out]: langType - see "enum LangType" for all valid values
return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTLANGTYPE, wParam, lParam);
```

### `NPPM_SETCURRENTLANGTYPE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETCURRENTLANGTYPE(0, int langType)`

Set a new programming language type to the current used document.
wParam: 0 (not used)
lParam[in]: langType - see "enum LangType" for all valid values
return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETCURRENTLANGTYPE, wParam, lParam);
```

### `NPPM_GETNBOPENFILES`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNBOPENFILES, wParam, lParam);
```

### `NPPM_GETOPENFILENAMES_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `BOOL NPPM_GETOPENFILENAMES_DEPRECATED(wchar_t** fileNames, int nbFileNames) - DEPRECATED: It is kept for the compatibility. Use NPPM_GETBUFFERIDFROMPOS & NPPM_GETFULLPATHFROMBUFFERID instead.`

Get the open files full paths of both views. User is responsible to allocate a big enough fileNames array by using NPPM_GETNBOPENFILES.
wParam[out]: fileNames - array of file path
lParam[in]: nbFileNames is the number of file path.
return value: The number of files copied into fileNames array

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETOPENFILENAMES_DEPRECATED, wParam, lParam);
```

### `NPPM_MODELESSDIALOG`

- **Status:** Depende do toolkit
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_MODELESSDIALOG, wParam, lParam);
```

### `NPPM_GETNBSESSIONFILES`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETNBSESSIONFILES (BOOL* pbIsValidXML, wchar_t* sessionFileName)`

Get the number of files to load in the session sessionFileName. sessionFileName should be a full path name of an xml file.
wParam[out]: pbIsValidXML, if the lParam pointer is null, then this parameter will be ignored. TRUE if XML is valid, otherwise FALSE.
lParam[in]: sessionFileName is XML session full path
return value: The number of files in XML session file

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNBSESSIONFILES, wParam, lParam);
```

### `NPPM_GETSESSIONFILES`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETSESSIONFILES (wchar_t** sessionFileArray, wchar_t* sessionFileName)`

the files' full path name from a session file.
wParam[out]: sessionFileArray is the array in which the files' full path of the same group are written. To allocate the array with the proper size, send message NPPM_GETNBSESSIONFILES.
lParam[in]: sessionFileName is XML session full path
Return FALSE on failure, TRUE on success

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETSESSIONFILES, wParam, lParam);
```

### `NPPM_SAVESESSION`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVESESSION, wParam, lParam);
```

### `NPPM_SAVECURRENTSESSION`

- **Status:** Planejada
- **Assinatura:** `wchar_t* NPPM_SAVECURRENTSESSION(0, wchar_t* sessionFileName)`

Saves the current opened files in Notepad++ as a group of files (session) as an xml file.
wParam: 0 (not used)
lParam[in]: sessionFileName is the xml full path name
Returns sessionFileName on success, NULL otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVECURRENTSESSION, wParam, lParam);
```

### `NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `BOOL NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED(wchar_t** fileNames, int nbFileNames) - DEPRECATED: It is kept for the compatibility. Use NPPM_GETBUFFERIDFROMPOS & NPPM_GETFULLPATHFROMBUFFERID instead.`

Get the open files full paths of main view. User is responsible to allocate an big enough fileNames array by using NPPM_GETNBOPENFILES.
wParam[out]: fileNames - array of file path
lParam[in]: nbFileNames is the number of file path.
return value: The number of files copied into fileNames array

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETOPENFILENAMESPRIMARY_DEPRECATED, wParam, lParam);
```

### `NPPM_GETOPENFILENAMESSECOND_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `BOOL NPPM_GETOPENFILENAMESSECOND_DEPRECATED(wchar_t** fileNames, int nbFileNames) - DEPRECATED: It is kept for the compatibility. Use NPPM_GETBUFFERIDFROMPOS & NPPM_GETFULLPATHFROMBUFFERID instead.`

Get the open files full paths of sub-view. User is responsible to allocate an big enough fileNames array by using NPPM_GETNBOPENFILES.
wParam[out]: fileNames - array of file path
lParam[in]: nbFileNames is the number of file path.
return value: The number of files copied into fileNames array

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETOPENFILENAMESSECOND_DEPRECATED, wParam, lParam);
```

### `NPPM_CREATESCINTILLAHANDLE`

- **Status:** Planejada
- **Assinatura:** `HWND NPPM_CREATESCINTILLAHANDLE(0, HWND hParent)`

A plugin can create a Scintilla for its usage by sending this message to Notepad++.
wParam: 0 (not used)
lParam[in]: hParent - If set (non NULL), it will be the parent window of this created Scintilla handle, otherwise the parent window is Notepad++
return the handle of created Scintilla handle

```cpp
::SendMessage(nppData._nppHandle, NPPM_CREATESCINTILLAHANDLE, wParam, lParam);
```

### `NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `BOOL NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED(0, HWND hScintilla) - DEPRECATED: It is kept for the compatibility.`

Notepad++ will deallocate every created Scintilla control on exit, this message returns TRUE but does nothing.
wParam: 0 (not used)
lParam[in]: hScintilla is Scintilla handle
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED, wParam, lParam);
```

### `NPPM_GETNBUSERLANG`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETNBUSERLANG(0, int* udlID)`

Get the number of user defined languages and, optionally, the starting menu id.
wParam: 0 (not used)
lParam[out]: udlID is optional, if not used set it to 0, otherwise an integer pointer is needed to retrieve the menu identifier.
Return the number of user defined languages identified

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNBUSERLANG, wParam, lParam);
```

### `NPPM_GETCURRENTDOCINDEX`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTDOCINDEX, wParam, lParam);
```

### `NPPM_SETSTATUSBAR`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETSTATUSBAR, wParam, lParam);
```

### `NPPM_GETMENUHANDLE`

- **Status:** Depende do toolkit
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETMENUHANDLE, wParam, lParam);
```

### `NPPM_ENCODESCI`

- **Status:** Planejada
- **Assinatura:** `int NPPM_ENCODESCI(int inView, 0)`

Changes current buffer in view to UTF-8.
wParam[in]: inView - main view (0) or sub-view (1)
lParam: 0 (not used)
return new UniMode, with the following value:
0: ANSI
1: UTF-8 with BOM
2: UTF-16 Big Ending with BOM
3: UTF-16 Little Ending with BOM
4: UTF-8 without BOM
5: uni7Bit
6: UTF-16 Big Ending without BOM
7: UTF-16 Little Ending without BOM

```cpp
::SendMessage(nppData._nppHandle, NPPM_ENCODESCI, wParam, lParam);
```

### `NPPM_DECODESCI`

- **Status:** Planejada
- **Assinatura:** `int NPPM_DECODESCI(int inView, 0)`

Changes current buffer in view to ANSI.
wParam[in]: inView - main view (0) or sub-view (1)
lParam: 0 (not used)
return old UniMode - see above

```cpp
::SendMessage(nppData._nppHandle, NPPM_DECODESCI, wParam, lParam);
```

### `NPPM_ACTIVATEDOC`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ACTIVATEDOC(int inView, int index2Activate)`

Switch to the document by the given view and index.
wParam[in]: inView - main view (0) or sub-view (1)
lParam[in]: index2Activate - index (in the view indicated above) where is the document to be activated
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ACTIVATEDOC, wParam, lParam);
```

### `NPPM_LAUNCHFINDINFILESDLG`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_LAUNCHFINDINFILESDLG(wchar_t * dir2Search, wchar_t * filtre)`

Launch Find in Files dialog and set "Find in" directory and filters with the given arguments.
wParam[in]: if dir2Search is not NULL, it will be set as working directory in which Notepad++ will search
lParam[in]: if filtre is not NULL, filtre string will be set into filter field
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_LAUNCHFINDINFILESDLG, wParam, lParam);
```

### `NPPM_DMMSHOW`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_DMMSHOW(0, HWND hDlg)`

Show the dialog which was previously registered by NPPM_DMMREGASDCKDLG.
wParam: 0 (not used)
lParam[in]: hDlg is the handle of dialog to show
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMSHOW, wParam, lParam);
```

### `NPPM_DMMHIDE`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_DMMHIDE(0, HWND hDlg)`

Hide the dialog which was previously registered by NPPM_DMMREGASDCKDLG.
wParam: 0 (not used)
lParam[in]: hDlg is the handle of dialog to hide
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMHIDE, wParam, lParam);
```

### `NPPM_DMMUPDATEDISPINFO`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_DMMUPDATEDISPINFO(0, HWND hDlg)`

Redraw the dialog.
wParam: 0 (not used)
lParam[in]: hDlg is the handle of dialog to redraw
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMUPDATEDISPINFO, wParam, lParam);
```

### `NPPM_DMMREGASDCKDLG`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_DMMREGASDCKDLG(0, DockedWidgetData* pData)`

Pass the necessary dockingData to Notepad++ in order to make your dialog dockable.
wParam: 0 (not used)
lParam[in]: pData is the pointer of DockedWidgetData (old name "tTbData"). Please check DockedWidgetData structure in "Docking.h"
Minimum information which needs to be filled out are hClient, pszName, dlgID, uMask and pszModuleName.
Notice that rcFloat and iPrevCont shouldn't be filled. They are used internally.
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMREGASDCKDLG, wParam, lParam);
```

### `NPPM_LOADSESSION`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_LOADSESSION(0, wchar_t* sessionFileName)`

Open all files of same session in Notepad++ via a xml format session file sessionFileName.
wParam: 0 (not used)
lParam[in]: sessionFileName is the full file path of session file to reload
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_LOADSESSION, wParam, lParam);
```

### `NPPM_DMMVIEWOTHERTAB`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL WM_DMM_VIEWOTHERTAB(0, wchar_t* name)`

Show the plugin dialog (switch to plugin tab) with the given name.
wParam: 0 (not used)
lParam[in]: name should be the same value as previously used to register the dialog (pszName of DockedWidgetData)
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMVIEWOTHERTAB, wParam, lParam);
```

### `NPPM_RELOADFILE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_RELOADFILE(BOOL withAlert, wchar_t *filePathName2Reload)`

Reload the document which matches with the given filePathName2Reload.
wParam: 0 (not used)
lParam[in]: filePathName2Reload is the full file path of document to reload
Return TRUE if reloading file succeeds, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_RELOADFILE, wParam, lParam);
```

### `NPPM_SWITCHTOFILE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SWITCHTOFILE(0, wchar_t* filePathName2switch)`

Switch to the document which matches with the given filePathName2switch.
wParam: 0 (not used)
lParam[in]: filePathName2switch is the full file path of document to switch
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SWITCHTOFILE, wParam, lParam);
```

### `NPPM_SAVECURRENTFILE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SAVECURRENTFILE(0, 0)`

Save current activated document.
wParam: 0 (not used)
lParam: 0 (not used)
Return TRUE if file is saved, otherwise FALSE (the file doesn't need to be saved, or other reasons).

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVECURRENTFILE, wParam, lParam);
```

### `NPPM_SAVEALLFILES`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SAVEALLFILES(0, 0)`

Save all opened document.
wParam: 0 (not used)
lParam: 0 (not used)
Return FALSE when no file needs to be saved, else TRUE if there is at least one file saved.

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVEALLFILES, wParam, lParam);
```

### `NPPM_SETMENUITEMCHECK`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_SETMENUITEMCHECK(UINT pluginCmdID, BOOL doCheck)`

Set or remove the check on a item of plugin menu and tool bar (if any).
wParam[in]: pluginCmdID is the plugin command ID which corresponds to the menu item: funcItem[X]._cmdID
lParam[in]: if doCheck value is TRUE, item will be checked, FALSE makes item unchecked.
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETMENUITEMCHECK, wParam, lParam);
```

### `NPPM_ADDTOOLBARICON_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_ADDTOOLBARICON_DEPRECATED, wParam, lParam);
```

### `NPPM_GETWINDOWSVERSION`

- **Status:** Somente Windows
- **Assinatura:** `winVer NPPM_GETWINDOWSVERSION(0, 0)`

Get OS (Windows) version.
wParam: 0 (not used)
lParam: 0 (not used)
Return enum winVer, which is defined at the beginning of this file

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETWINDOWSVERSION, wParam, lParam);
```

### `NPPM_DMMGETPLUGINHWNDBYNAME`

- **Status:** Depende do toolkit
- **Assinatura:** `HWND NPPM_DMMGETPLUGINHWNDBYNAME(const wchar_t *windowName, const wchar_t *moduleName)`

Retrieve the dialog handle corresponds to the windowName and moduleName. You may need this message if you want to communicate with another plugin "dockable" dialog.
wParam[in]: windowName - if windowName is NULL, then the first found window handle which matches with the moduleName will be returned
lParam[in] : moduleName - if moduleName is NULL, then return value is NULL
Return NULL if moduleName is NULL. If windowName is NULL, then the first found window handle which matches with the moduleName will be returned.

```cpp
::SendMessage(nppData._nppHandle, NPPM_DMMGETPLUGINHWNDBYNAME, wParam, lParam);
```

### `NPPM_MAKECURRENTBUFFERDIRTY`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_MAKECURRENTBUFFERDIRTY(0, 0)`

Make the current document dirty, aka set the save state to unsaved.
wParam: 0 (not used)
lParam: 0 (not used)
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_MAKECURRENTBUFFERDIRTY, wParam, lParam);
```

### `NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `THEMEAPI NPPM_GETENABLETHEMETEXTUREFUNC(0, 0) -- DEPRECATED: plugin can use EnableThemeDialogTexture directly from uxtheme.h instead`

Get "EnableThemeDialogTexture" function address.
wParam: 0 (not used)
lParam: 0 (not used)
Return a proc address or NULL

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED, wParam, lParam);
```

### `NPPM_GETPLUGINSCONFIGDIR`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETPLUGINSCONFIGDIR(int strLen, wchar_t *str)`

Get user's plugin config directory path. It's useful if plugins want to save/load parameters for the current user
wParam[in]: strLen is length of  allocated buffer in which directory path is copied
lParam[out] : str is the allocated buffere. User should call this message twice -
The 1st call with "str" be NULL to get the required number of wchar_t (not including the terminating nul character)
The 2nd call to allocate "str" buffer with the 1st call's return value + 1, then call it again to get the path
Return value: The 1st call - the number of wchar_t to copy.
The 2nd call - FALSE on failure, TRUE on success

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETPLUGINSCONFIGDIR, wParam, lParam);
```

### `NPPM_MSGTOPLUGIN`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_MSGTOPLUGIN, wParam, lParam);
```

### `NPPM_MENUCOMMAND`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_MENUCOMMAND(0, int cmdID)`

Run Notepad++ command with the given command ID.
wParam: 0 (not used)
lParam[in]: cmdID - See "menuCmdID.h" for all the Notepad++ menu command items
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_MENUCOMMAND, wParam, lParam);
```

### `NPPM_TRIGGERTABBARCONTEXTMENU`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_TRIGGERTABBARCONTEXTMENU(int inView, int index2Activate)`

Switch to the document by the given view and index and trigger the context menu
wParam[in]: inView - main view (0) or sub-view (1)
lParam[in]: index2Activate - index (in the view indicated above) where is the document to have the context menu
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_TRIGGERTABBARCONTEXTMENU, wParam, lParam);
```

### `NPPM_GETNPPVERSION`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETNPPVERSION(BOOL ADD_ZERO_PADDING, 0)`

Get Notepad++ version.
wParam[in]: ADD_ZERO_PADDING (see below)
lParam: 0 (not used)
return value:
HIWORD(returned_value) is major part of version: the 1st number
LOWORD(returned_value) is minor part of version: the 3 last numbers
ADD_ZERO_PADDING == TRUE
version  | HIWORD | LOWORD
------------------------------
8.9.6.4  | 8      | 964
9        | 9      | 0
6.9      | 6      | 900
6.6.6    | 6      | 660
13.6.6.6 | 13     | 666
ADD_ZERO_PADDING == FALSE
version  | HIWORD | LOWORD
------------------------------
8.9.6.4  | 8      | 964
9        | 9      | 0
6.9      | 6      | 9
6.6.6    | 6      | 66
13.6.6.6 | 13     | 666

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNPPVERSION, wParam, lParam);
```

### `NPPM_HIDETABBAR`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_HIDETABBAR(0, BOOL hideOrNot)`

Hide (or show) tab bar.
wParam: 0 (not used)
lParam[in]: if hideOrNot is set as TRUE then tab bar will be hidden, otherwise it'll be shown.
return value: the old status value

```cpp
::SendMessage(nppData._nppHandle, NPPM_HIDETABBAR, wParam, lParam);
```

### `NPPM_ISTABBARHIDDEN`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_ISTABBARHIDDEN(0, 0)`

Get tab bar status.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if tool bar is hidden, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISTABBARHIDDEN, wParam, lParam);
```

### `NPPM_GETPOSFROMBUFFERID`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETPOSFROMBUFFERID(UINT_PTR bufferID, int priorityView)`

Get document position (VIEW and INDEX) from a buffer ID, according priorityView.
wParam[in]: BufferID of document
lParam[in]: priorityView is the target VIEW. However, if the given bufferID cannot be found in the target VIEW, the other VIEW will be searched.
Return -1 if the bufferID non existing, else return value contains VIEW & INDEX:
VIEW takes 2 highest bits and INDEX (0 based) takes the rest (30 bits)
Here's the values for the view:
MAIN_VIEW 0
SUB_VIEW  1
if priorityView set to SUB_VIEW, then SUB_VIEW will be search firstly

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETPOSFROMBUFFERID, wParam, lParam);
```

### `NPPM_GETFULLPATHFROMBUFFERID`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETFULLPATHFROMBUFFERID(UINT_PTR bufferID, wchar_t* fullFilePath)`

Get full path file name from a bufferID (the pointer of buffer).
wParam[in]: bufferID
lParam[out]: fullFilePath - User should call it with fullFilePath be NULL to get the number of wchar_t (not including the nul character),
allocate fullFilePath with the return values + 1, then call it again to get full path file name
Return -1 if the bufferID non existing, otherwise the number of wchar_t copied/to copy

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETFULLPATHFROMBUFFERID, wParam, lParam);
```

### `NPPM_GETBUFFERIDFROMPOS`

- **Status:** Planejada
- **Assinatura:** `UINT_PTR NPPM_GETBUFFERIDFROMPOS(int index, int iView)`

Get the document bufferID from the given position (iView & index).
wParam[in]: Position (0 based) of document
lParam[in]: Main or sub View in which document is, 0 = Main, 1 = Sub
Returns NULL if invalid, otherwise bufferID

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETBUFFERIDFROMPOS, wParam, lParam);
```

### `NPPM_GETCURRENTBUFFERID`

- **Status:** Planejada
- **Assinatura:** `UINT_PTR NPPM_GETCURRENTBUFFERID(0, 0)`

Get active document BufferID.
wParam: 0 (not used)
lParam: 0 (not used)
Return active document BufferID

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTBUFFERID, wParam, lParam);
```

### `NPPM_RELOADBUFFERID`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_RELOADBUFFERID(UINT_PTR bufferID, BOOL alert)`

Reloads document with the given BufferID
wParam[in]: BufferID of document to reload
lParam[in]: set TRUE to let user confirm or reject the reload; setting FALSE will reload with no alert.
Returns TRUE on success, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_RELOADBUFFERID, wParam, lParam);
```

### `NPPM_GETBUFFERLANGTYPE`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETBUFFERLANGTYPE(UINT_PTR bufferID, 0)`

Retrieves the language type of the document with the given bufferID.
wParam[in]: BufferID of document to get LangType from
lParam: 0 (not used)
Returns as int, see LangType. -1 on error

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETBUFFERLANGTYPE, wParam, lParam);
```

### `NPPM_SETBUFFERLANGTYPE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETBUFFERLANGTYPE(UINT_PTR bufferID, int langType)`

Set the language type of the document based on the given bufferID.
wParam[in]: BufferID to set LangType of
lParam[in]: langType as int, enum LangType for valid values (L_USER and L_EXTERNAL are not supported)
Returns TRUE on success, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETBUFFERLANGTYPE, wParam, lParam);
```

### `NPPM_GETBUFFERENCODING`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETBUFFERENCODING(UINT_PTR bufferID, 0)`

Get encoding from the document with the given bufferID
wParam[in]: BufferID to get encoding from
lParam: 0 (not used)
returns -1 on error, otherwise UniMode, with the following value:
0: ANSI
1: UTF-8 with BOM
2: UTF-16 Big Ending with BOM
3: UTF-16 Little Ending with BOM
4: UTF-8 without BOM
5: uni7Bit
6: UTF-16 Big Ending without BOM
7: UTF-16 Little Ending without BOM

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETBUFFERENCODING, wParam, lParam);
```

### `NPPM_SETBUFFERENCODING`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETBUFFERENCODING(UINT_PTR bufferID, int encoding)`

Set encoding to the document with the given bufferID
wParam: BufferID to set encoding of
lParam: encoding, see UniMode value in NPPM_GETBUFFERENCODING (above)
Returns TRUE on success, FALSE otherwise
Can only be done on new, unedited files

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETBUFFERENCODING, wParam, lParam);
```

### `NPPM_GETBUFFERFORMAT`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETBUFFERFORMAT(UINT_PTR bufferID, 0)`

Get the EOL format of the document with given bufferID.
wParam[in]: BufferID to get EolType format from
lParam: 0 (not used)
Returned value is  -1 on error, otherwise EolType format:
0: Windows (CRLF)
1: Macos (CR)
2: Unix (LF)
3. Unknown

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETBUFFERFORMAT, wParam, lParam);
```

### `NPPM_SETBUFFERFORMAT`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETBUFFERFORMAT(UINT_PTR bufferID, int format)`

Set the EOL format to the document with given bufferID.
wParam[in]: BufferID to set EolType format of
lParam[in]: EolType format. For EolType format value, see NPPM_GETBUFFERFORMAT (above)
Returns TRUE on success, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETBUFFERFORMAT, wParam, lParam);
```

### `NPPM_HIDETOOLBAR`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_HIDETOOLBAR(0, BOOL hideOrNot)`

Hide (or show) the toolbar.
wParam: 0 (not used)
lParam[in]: if hideOrNot is set as TRUE then tool bar will be hidden, otherwise it'll be shown.
return value: the old status value

```cpp
::SendMessage(nppData._nppHandle, NPPM_HIDETOOLBAR, wParam, lParam);
```

### `NPPM_ISTOOLBARHIDDEN`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_ISTOOLBARHIDDEN(0, 0)`

Get toolbar status.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if tool bar is hidden, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISTOOLBARHIDDEN, wParam, lParam);
```

### `NPPM_HIDEMENU`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_HIDEMENU(0, BOOL hideOrNot)`

Hide (or show) menu bar.
wParam: 0 (not used)
lParam[in]: if hideOrNot is set as TRUE then menu will be hidden, otherwise it'll be shown.
return value: the old status value

```cpp
::SendMessage(nppData._nppHandle, NPPM_HIDEMENU, wParam, lParam);
```

### `NPPM_ISMENUHIDDEN`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_ISMENUHIDDEN(0, 0)`

Get menu bar status.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if menu bar is hidden, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISMENUHIDDEN, wParam, lParam);
```

### `NPPM_HIDESTATUSBAR`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_HIDESTATUSBAR(0, BOOL hideOrNot)`

Hide (or show) status bar.
wParam: 0 (not used)
lParam[in]: if hideOrNot is set as TRUE then status bar will be hidden, otherwise it'll be shown.
return value: the old status value

```cpp
::SendMessage(nppData._nppHandle, NPPM_HIDESTATUSBAR, wParam, lParam);
```

### `NPPM_ISSTATUSBARHIDDEN`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ISSTATUSBARHIDDEN(0, 0)`

Get status bar status.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if status bar is hidden, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISSTATUSBARHIDDEN, wParam, lParam);
```

### `NPPM_GETSHORTCUTBYCMDID`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETSHORTCUTBYCMDID(int cmdID, ShortcutKey* sk)`

Get your plugin command current mapped shortcut into sk via cmdID.
wParam[in]: cmdID is your plugin command ID
lParam[out]: sk is a pointer of ShortcutKey strcture which will receive the requested CMD shortcut. It should be allocated in the plugin before being used.
For ShortcutKey strcture, see in "PluginInterface.h". You may need it after getting NPPN_READY notification.
return value: TRUE if this function call is successful and shortcut is enable, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETSHORTCUTBYCMDID, wParam, lParam);
```

### `NPPM_DOOPEN`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_DOOPEN(0, const wchar_t* fullPathName2Open)`

Open a file with given fullPathName2Open.
If fullPathName2Open has been already opened in Notepad++, the it will be activated and becomes the current document.
wParam: 0 (not used)
lParam[in]: fullPathName2Open indicates the full file path name to be opened
The return value is TRUE if the operation is successful, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DOOPEN, wParam, lParam);
```

### `NPPM_SAVECURRENTFILEAS`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SAVECURRENTFILEAS (BOOL saveAsCopy, const wchar_t* filename)`

Save the current activated document.
wParam[in]: saveAsCopy must be either FALSE to save, or TRUE to save a copy of the current filename ("Save a Copy As..." action)
lParam[in]: filename indicates the full file path name to be saved
The return value is TRUE if the operation is successful, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVECURRENTFILEAS, wParam, lParam);
```

### `NPPM_GETCURRENTNATIVELANGENCODING`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETCURRENTNATIVELANGENCODING(0, 0)`

Get the code page associated with the current localisation of Notepad++.
wParam: 0 (not used)
lParam: 0 (not used)
return value: the current native language encoding

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTNATIVELANGENCODING, wParam, lParam);
```

### `NPPM_ALLOCATESUPPORTED_DEPRECATED`

- **Status:** Obsoleta
- **Assinatura:** `DEPRECATED: the message has been made (since 2010 AD) for checking if NPPM_ALLOCATECMDID is supported. This message is no more needed.`

BOOL NPPM_ALLOCATESUPPORTED_DEPRECATED(0, 0)
Get NPPM_ALLOCATECMDID supported status. Use to identify if subclassing is necessary
wParam: 0 (not used)
lParam: 0 (not used)
returns TRUE if NPPM_ALLOCATECMDID is supported

```cpp
::SendMessage(nppData._nppHandle, NPPM_ALLOCATESUPPORTED_DEPRECATED, wParam, lParam);
```

### `NPPM_ALLOCATECMDID`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ALLOCATECMDID(int numberRequested, int* startNumber)`

Obtain a number of consecutive menu item IDs for creating menus dynamically, with the guarantee of these IDs not clashing with any other plugins.
wParam[in]: numberRequested is the number of ID you request for the reservation
lParam[out]: startNumber will be set to the initial command ID if successful
Returns: TRUE if successful, FALSE otherwise. startNumber will also be set to 0 if unsuccessful
Example: If a plugin needs 4 menu item ID, the following code can be used:
int idBegin;
BOOL isAllocatedSuccessful = ::SendMessage(nppData._nppHandle, NPPM_ALLOCATECMDID, 4, &idBegin);
if isAllocatedSuccessful is TRUE, and value of idBegin is 46581
then menu item ID 46581, 46582, 46583 and 46584 are preserved by Notepad++, and they are safe to be used by the plugin.

```cpp
::SendMessage(nppData._nppHandle, NPPM_ALLOCATECMDID, wParam, lParam);
```

### `NPPM_ALLOCATEMARKER`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ALLOCATEMARKER(int numberRequested, int* startNumber)`

Allocate a number of consecutive marker IDs to a plugin: if a plugin need to add a marker on Notepad++'s Scintilla marker margin,
it has to use this message to get marker number, in order to prevent from the conflict with the other plugins.
wParam[in]: numberRequested is the number of ID you request for the reservation
lParam[out]: startNumber will be set to the initial command ID if successful
Return TRUE if successful, FALSE otherwise. startNumber will also be set to 0 if unsuccessful
Example: If a plugin needs 3 marker ID, the following code can be used:
int idBegin;
BOOL isAllocatedSuccessful = ::SendMessage(nppData._nppHandle, NPPM_ALLOCATEMARKER, 3, &idBegin);
if isAllocatedSuccessful is TRUE, and value of idBegin is 16
then marker ID 16, 17 and 18 are preserved by Notepad++, and they are safe to be used by the plugin.

```cpp
::SendMessage(nppData._nppHandle, NPPM_ALLOCATEMARKER, wParam, lParam);
```

### `NPPM_GETLANGUAGENAME`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETLANGUAGENAME(LangType langType, wchar_t* langName)`

Get programming language name from the given language type (enum LangType).
wParam[in]: langType is the number of LangType
lParam[out]: langName is the buffer to receive the language name string
Return value is the number of copied character / number of character to copy (\0 is not included)
You should call this function 2 times - the first time you pass langName as NULL to get the number of characters to copy.
You allocate a buffer of the length of (the number of characters + 1) then call NPPM_GETLANGUAGENAME function the 2nd time
by passing allocated buffer as argument langName

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETLANGUAGENAME, wParam, lParam);
```

### `NPPM_GETLANGUAGEDESC`

- **Status:** Planejada
- **Assinatura:** `INT NPPM_GETLANGUAGEDESC(int langType, wchar_t *langDesc)`

Get programming language short description from the given language type (enum LangType)
wParam[in]: langType is the number of LangType
lParam[out]: langDesc is the buffer to receive the language description string
Return value is the number of copied character / number of character to copy (\0 is not included)
You should call this function 2 times - the first time you pass langDesc as NULL to get the number of characters to copy.
You allocate a buffer of the length of (the number of characters + 1) then call NPPM_GETLANGUAGEDESC function the 2nd time
by passing allocated buffer as argument langDesc

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETLANGUAGEDESC, wParam, lParam);
```

### `NPPM_SHOWDOCLIST`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SHOWDOCLIST(0, BOOL toShowOrNot)`

Show or hide the Document List panel.
wParam: 0 (not used)
lParam[in]: toShowOrNot - if toShowOrNot is TRUE, the Document List panel is shown otherwise it is hidden.
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SHOWDOCLIST, wParam, lParam);
```

### `NPPM_ISDOCLISTSHOWN`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ISDOCLISTSHOWN(0, 0)`

Checks the visibility of the Document List panel.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if the Document List panel is currently shown, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISDOCLISTSHOWN, wParam, lParam);
```

### `NPPM_GETAPPDATAPLUGINSALLOWED`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETAPPDATAPLUGINSALLOWED(0, 0)`

Check to see if loading plugins from "%APPDATA%\..\Local\Notepad++\plugins" is allowed.
wParam: 0 (not used)
lParam: 0 (not used)
return value: TRUE if loading plugins from %APPDATA% is allowed, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETAPPDATAPLUGINSALLOWED, wParam, lParam);
```

### `NPPM_GETCURRENTVIEW`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETCURRENTVIEW(0, 0)`

Get the current used view.
wParam: 0 (not used)
lParam: 0 (not used)
Return: current edit view of Notepad++. Only 2 possible values: 0 = Main, 1 = Secondary

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTVIEW, wParam, lParam);
```

### `NPPM_DOCLISTDISABLEEXTCOLUMN`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_DOCLISTDISABLEEXTCOLUMN(0, BOOL disableOrNot)`

Disable or enable extension column of Document List
wParam: 0 (not used)
lParam[in]: disableOrNot - if disableOrNot is TRUE, extension column is hidden otherwise it is visible.
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DOCLISTDISABLEEXTCOLUMN, wParam, lParam);
```

### `NPPM_DOCLISTDISABLEPATHCOLUMN`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_DOCLISTDISABLEPATHCOLUMN(0, BOOL disableOrNot)`

Disable or enable path column of Document List
wParam: 0 (not used)
lParam[in]: disableOrNot - if disableOrNot is TRUE, extension column is hidden otherwise it is visible.
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DOCLISTDISABLEPATHCOLUMN, wParam, lParam);
```

### `NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR(0, 0)`

Get the current editor default foreground color.
wParam: 0 (not used)
lParam: 0 (not used)
Return: the color as integer with hex format being 0x00bbggrr

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETEDITORDEFAULTFOREGROUNDCOLOR, wParam, lParam);
```

### `NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR(0, 0)`

Get the current editor default background color.
wParam: 0 (not used)
lParam: 0 (not used)
Return: the color as integer with hex format being 0x00bbggrr

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETEDITORDEFAULTBACKGROUNDCOLOR, wParam, lParam);
```

### `NPPM_SETSMOOTHFONT`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETSMOOTHFONT(0, BOOL setSmoothFontOrNot)`

Set (or remove) smooth font. The API uses underlying Scintilla command SCI_SETFONTQUALITY to manage the font quality.
wParam: 0 (not used)
lParam[in]: setSmoothFontOrNot - if value is TRUE, this message sets SC_EFF_QUALITY_LCD_OPTIMIZED else SC_EFF_QUALITY_DEFAULT
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETSMOOTHFONT, wParam, lParam);
```

### `NPPM_SETEDITORBORDEREDGE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETEDITORBORDEREDGE(0, BOOL withEditorBorderEdgeOrNot)`

Add (or remove) an additional sunken edge style to the Scintilla window else it removes the extended style from the window.
wParam: 0 (not used)
lParam[in]: withEditorBorderEdgeOrNot - TRUE for adding border edge on Scintilla window, FALSE for removing it
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETEDITORBORDEREDGE, wParam, lParam);
```

### `NPPM_SAVEFILE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SAVEFILE(0, const wchar_t *fileNameToSave)`

Save the file (opened in Notepad++) with the given full file name path.
wParam: 0 (not used)
lParam[in]: fileNameToSave must be the full file path for the file to be saved.
Return TRUE on success, FALSE on fileNameToSave is not found

```cpp
::SendMessage(nppData._nppHandle, NPPM_SAVEFILE, wParam, lParam);
```

### `NPPM_DISABLEAUTOUPDATE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_DISABLEAUTOUPDATE(0, 0)`

Disable Notepad++ auto-update.
wParam: 0 (not used)
lParam: 0 (not used)
Return TRUE

```cpp
::SendMessage(nppData._nppHandle, NPPM_DISABLEAUTOUPDATE, wParam, lParam);
```

### `NPPM_REMOVESHORTCUTBYCMDID`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_REMOVESHORTCUTBYCMDID(int pluginCmdID, 0)`

Remove the assigned shortcut mapped to pluginCmdID
wParam[in]: pluginCmdID
lParam: 0 (not used)
return value: TRUE if function call is successful, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_REMOVESHORTCUTBYCMDID, wParam, lParam);
```

### `NPPM_GETPLUGINHOMEPATH`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETPLUGINHOMEPATH(size_t strLen, wchar_t* pluginRootPath)`

Get plugin home root path. It's useful if plugins want to get its own path by appending <pluginFolderName> which is the name of plugin without extension part.
wParam[in]: strLen - size of allocated buffer "pluginRootPath"
lParam[out]: pluginRootPath - Users should call it with pluginRootPath be NULL to get the required number of wchar_t (not including the terminating nul character),
allocate pluginRootPath buffer with the return value + 1, then call it again to get the path.
Return the number of wchar_t copied/to copy, 0 on copy failed

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETPLUGINHOMEPATH, wParam, lParam);
```

### `NPPM_GETSETTINGSONCLOUDPATH`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETSETTINGSCLOUDPATH(size_t strLen, wchar_t *settingsOnCloudPath)`

Get settings on cloud path. It's useful if plugins want to store its settings on Cloud, if this path is set.
wParam[in]: strLen - size of allocated buffer "settingsOnCloudPath"
lParam[out]: settingsOnCloudPath - Users should call it with settingsOnCloudPath be NULL to get the required number of wchar_t (not including the terminating nul character),
allocate settingsOnCloudPath buffer with the return value + 1, then call it again to get the path.
Returns the number of wchar_t copied/to copy. If the return value is 0, then this path is not set, or the "strLen" is not enough to copy the path.

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETSETTINGSONCLOUDPATH, wParam, lParam);
```

### `NPPM_SETLINENUMBERWIDTHMODE`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETLINENUMBERWIDTHMODE, wParam, lParam);
```

### `NPPM_GETLINENUMBERWIDTHMODE`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETLINENUMBERWIDTHMODE(0, 0)`

Get line number margin width in dynamic width mode (LINENUMWIDTH_DYNAMIC) or constant width mode (LINENUMWIDTH_CONSTANT)
wParam: 0 (not used)
lParam: 0 (not used)
Return current line number margin width mode (LINENUMWIDTH_DYNAMIC or LINENUMWIDTH_CONSTANT)

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETLINENUMBERWIDTHMODE, wParam, lParam);
```

### `NPPM_ADDTOOLBARICON_FORDARKMODE`

- **Status:** Depende do toolkit
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_ADDTOOLBARICON_FORDARKMODE, wParam, lParam);
```

### `NPPM_GETEXTERNALLEXERAUTOINDENTMODE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETEXTERNALLEXERAUTOINDENTMODE(const wchar_t* languageName, ExternalLexerAutoIndentMode* autoIndentMode)`

Get ExternalLexerAutoIndentMode for an installed external programming language.
wParam[in]: languageName is external language name to search
lParam[out]: autoIndentMode could receive one of three following values
- Standard (0) means Notepad++ will keep the same TAB indentation between lines;
- C_Like (1) means Notepad++ will perform a C-Language style indentation for the selected external language;
- Custom (2) means a Plugin will be controlling auto-indentation for the current language.
returned values: TRUE for successful searches, otherwise FALSE.

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETEXTERNALLEXERAUTOINDENTMODE, wParam, lParam);
```

### `NPPM_SETEXTERNALLEXERAUTOINDENTMODE`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETEXTERNALLEXERAUTOINDENTMODE(const wchar_t* languageName, ExternalLexerAutoIndentMode autoIndentMode)`

Set ExternalLexerAutoIndentMode for an installed external programming language.
wParam[in]: languageName is external language name to set
lParam[in]: autoIndentMode could receive one of three following values
- Standard (0) means Notepad++ will keep the same TAB indentation between lines;
- C_Like (1) means Notepad++ will perform a C-Language style indentation for the selected external language;
- Custom (2) means a Plugin will be controlling auto-indentation for the current language.
return value: TRUE if function call was successful, otherwise FALSE.

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETEXTERNALLEXERAUTOINDENTMODE, wParam, lParam);
```

### `NPPM_ISAUTOINDENTON`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ISAUTOINDENTON(0, 0)`

Get the current use Auto-Indentation setting in Notepad++ Preferences.
wParam: 0 (not used)
lParam: 0 (not used)
Return TRUE if Auto-Indentation is on, FALSE otherwise

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISAUTOINDENTON, wParam, lParam);
```

### `NPPM_GETCURRENTMACROSTATUS`

- **Status:** Planejada
- **Assinatura:** `MacroStatus NPPM_GETCURRENTMACROSTATUS(0, 0)`

Get current enum class MacroStatus { Idle, RecordInProgress, RecordingStopped, PlayingBack }
wParam: 0 (not used)
lParam: 0 (not used)
Return MacroStatus as int:
0: Idle - macro is not in use and it's empty
1: RecordInProgress - macro is currently being recorded
2: RecordingStopped - macro recording has been stopped
3: PlayingBack - macro is currently being played back

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTMACROSTATUS, wParam, lParam);
```

### `NPPM_ISDARKMODEENABLED`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_ISDARKMODEENABLED(0, 0)`

Get Notepad++ Dark Mode status (ON or OFF).
wParam: 0 (not used)
lParam: 0 (not used)
Return TRUE if Dark Mode is enable, otherwise FALSE

```cpp
::SendMessage(nppData._nppHandle, NPPM_ISDARKMODEENABLED, wParam, lParam);
```

### `NPPM_GETDARKMODECOLORS`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_GETDARKMODECOLORS (size_t cbSize, NppDarkMode::Colors* returnColors)`

Get the colors used in Dark Mode.
wParam[in]: cbSize must be filled with sizeof(NppDarkMode::Colors).
lParam[out]: returnColors must be a pre-allocated NppDarkMode::Colors struct.
Return TRUE when successful, FALSE otherwise.
You need to uncomment the following code to use NppDarkMode::Colors structure:
namespace NppDarkMode
{
struct Colors
{
COLORREF background = 0;
COLORREF softerBackground = 0;
COLORREF hotBackground = 0;
COLORREF pureBackground = 0;
COLORREF errorBackground = 0;
COLORREF text = 0;
COLORREF darkerText = 0;
COLORREF disabledText = 0;
COLORREF linkText = 0;
COLORREF edge = 0;
COLORREF hotEdge = 0;
COLORREF disabledEdge = 0;
};
}
Note: in the case of calling failure ("false" is returned), you may need to change NppDarkMode::Colors structure to:
https://github.com/notepad-plus-plus/notepad-plus-plus/blob/master/PowerEditor/src/NppDarkMode.h#L32

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETDARKMODECOLORS, wParam, lParam);
```

### `NPPM_GETCURRENTCMDLINE`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETCURRENTCMDLINE(size_t strLen, wchar_t *commandLineStr)`

Get the Current Command Line string.
Users should call it with commandLineStr as NULL to get the required number of wchar_t (not including the terminating nul character),
allocate commandLineStr buffer with the return value + 1, then call it again to get the current command line string.
wParam[in]: strLen is "commandLineStr" buffer length
lParam[out]: commandLineStr receives all copied command line string
Return the number of wchar_t copied/to copy

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTCMDLINE, wParam, lParam);
```

### `NPPM_CREATELEXER`

- **Status:** Planejada
- **Assinatura:** `void* NPPM_CREATELEXER(0, const wchar_t* lexer_name)`

Get the ILexer pointer created by Lexilla. Call the lexilla "CreateLexer()" function to allow plugins to set the lexer for a Scintilla instance created by NPPM_CREATESCINTILLAHANDLE.
wParam: 0 (not used)
lParam[in]: lexer_name is the name of the lexer
Return the ILexer pointer

```cpp
::SendMessage(nppData._nppHandle, NPPM_CREATELEXER, wParam, lParam);
```

### `NPPM_GETBOOKMARKID`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETBOOKMARKID(0, 0)`

Get the bookmark ID - use this API to get bookmark ID dynamically that guarantees you get always the right bookmark ID even it's been changed through the different versions.
wParam: 0 (not used)
lParam: 0 (not used)
Return bookmark ID

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETBOOKMARKID, wParam, lParam);
```

### `NPPM_DARKMODESUBCLASSANDTHEME`

- **Status:** Depende do toolkit
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_DARKMODESUBCLASSANDTHEME, wParam, lParam);
```

### `NPPM_ALLOCATEINDICATOR`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ALLOCATEINDICATOR(int numberRequested, int* startNumber)`

Allocates an indicator number to a plugin: if a plugin needs to add an indicator,
it has to use this message to get the indicator number, in order to prevent a conflict with the other plugins.
wParam[in]: numberRequested is the number of ID you request for the reservation
lParam[out]: startNumber will be set to the initial command ID if successful
Return TRUE if successful, FALSE otherwise. startNumber will also be set to 0 if unsuccessful
Example: If a plugin needs 1 indicator ID, the following code can be used :
int idBegin;
BOOL isAllocatedSuccessful = ::SendMessage(nppData._nppHandle, NPPM_ALLOCATEINDICATOR, 1, &idBegin);
if isAllocatedSuccessful is TRUE, and value of idBegin is 7
then indicator ID 7 is preserved by Notepad++, and it is safe to be used by the plugin.

```cpp
::SendMessage(nppData._nppHandle, NPPM_ALLOCATEINDICATOR, wParam, lParam);
```

### `NPPM_GETTABCOLORID`

- **Status:** Depende do toolkit
- **Assinatura:** `int NPPM_GETTABCOLORID(int view, int tabIndex)`

Get the tab color ID with given tab index and view.
wParam[in]: view - main view (0) or sub-view (1) or -1 (active view)
lParam[in]: tabIndex - index (in the view indicated above). -1 for currently active tab
Return tab color ID which contains the following values: 0 (yellow), 1 (green), 2 (blue), 3 (orange), 4 (pink) or -1 (no color)
Note: there's no symmetric command NPPM_SETTABCOLORID. Plugins can use NPPM_MENUCOMMAND to set current tab color with the desired tab color ID.

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETTABCOLORID, wParam, lParam);
```

### `NPPM_SETUNTITLEDNAME`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_SETUNTITLEDNAME(BufferID id, const wchar_t* newName)`

Rename the tab name for an untitled tab.
wParam[in]: id - BufferID of the tab. -1 for currently active tab
lParam[in]: newName - the desired new name of the tab
Return TRUE upon success; FALSE upon failure

```cpp
::SendMessage(nppData._nppHandle, NPPM_SETUNTITLEDNAME, wParam, lParam);
```

### `NPPM_GETNATIVELANGFILENAME`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETNATIVELANGFILENAME(size_t strLen, char* nativeLangFileName)`

Get the Current native language file name string. Use it after getting NPPN_READY notification to find out which native language is used.
Users should call it with nativeLangFileName as NULL to get the required number of char (not including the terminating nul character),
allocate language file name string buffer with the return value + 1, then call it again to get the current native language file name string.
If there's no localization file applied, the returned value is 0.
wParam[in]: strLen is "language file name string" buffer length
lParam[out]: language file name string receives all copied native language file name string
Return the number of char copied/to copy

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNATIVELANGFILENAME, wParam, lParam);
```

### `NPPM_ADDSCNMODIFIEDFLAGS`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_ADDSCNMODIFIEDFLAGS(0, unsigned long scnModifiedFlags2Add)`

Add the necessary SCN_MODIFIED flags so that your plugin will receive the SCN_MODIFIED notification for these events, enabling your specific treatments.
By default, Notepad++ only forwards SCN_MODIFIED with the following 5 flags/events:
SC_MOD_DELETETEXT | SC_MOD_INSERTTEXT | SC_PERFORMED_UNDO | SC_PERFORMED_REDO | SC_MOD_CHANGEINDICATOR to plugins.
If your plugin needs to process other SCN_MODIFIED events, you should add the required flags by sending this message to Notepad++. You can send it immediately after receiving NPPN_READY,
or only when your plugin needs to listen to specific events (to avoid penalizing Notepad++'s performance). Just ensure that the message is sent only once.
wParam: 0 (not used)
lParam[in]: scnModifiedFlags2Add - Scintilla SCN_MODIFIED flags to add.
Return TRUE
Example:
extern "C" __declspec(dllexport) void beNotified(SCNotification* notifyCode)
{
switch (notifyCode->nmhdr.code)
{
case NPPN_READY:
{
// Add SC_MOD_BEFOREDELETE and SC_MOD_BEFOREINSERT to listen to the 2 events of SCN_MODIFIED
::SendMessage(nppData._nppHandle, NPPM_ADDSCNMODIFIEDFLAGS, 0, SC_MOD_BEFOREDELETE | SC_MOD_BEFOREINSERT);
}
break;
...
}
...
}

```cpp
::SendMessage(nppData._nppHandle, NPPM_ADDSCNMODIFIEDFLAGS, wParam, lParam);
```

### `NPPM_GETTOOLBARICONSETCHOICE`

- **Status:** Depende do toolkit
- **Assinatura:** `BOOL NPPM_GETTOOLBARICONSETCHOICE(0, 0)`

Get Notepad++ toolbar icon set choice (Fluent UI: small, Fluent UI: large, Filled Fluent UI: small, Filled Fluent UI: large and Standard icons: small.
wParam: 0 (not used)
lParam: 0 (not used)
Return toolbar icon set choice as an integer value. Here are 5 possible values:
0 (Fluent UI: small), 1 (Fluent UI: large), 2 (Filled Fluent UI: small), 3 (Filled Fluent UI: large) and 4 (Standard icons: small).

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETTOOLBARICONSETCHOICE, wParam, lParam);
```

### `NPPM_GETNPPSETTINGSDIRPATH`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETNPPSETTINGSDIRPATH(size_t strLen, wchar_t *settingsDirPath)`

Get path for the active Notepad++ settings: it will use -settingsDir path if that's defined; if not, it will use Cloud directory if that's defined;
if not, it will use the AppData settings directory, or finally the installation path. This allows plugins to have one interface to find out
where the active Notepad++ settings are stored, whichever location they are currently set to.
wParam[in]: strLen - size of allocated buffer "settingsDirPath"
lParam[out]: settingsDirPath - Users should call it with settingsDirPath be NULL to get the required number of wchar_t (not including the terminating nul character),
allocate settingsDirPath buffer with the return value + 1, then call it again to get the path.
Returns the number of wchar_t copied/to copy. If the return value is 0, then the "strLen" is not enough to copy the path, or the settings path could not be determined.
Note: This message is for the active Notepad++ configuration location.  If you are looking for the settings directory for plugins (...\Plugins\Config\),
use NPPM_GETPLUGINSCONFIGDIR instead.

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNPPSETTINGSDIRPATH, wParam, lParam);
```

### `NPPM_GETFULLCURRENTPATH`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETFULLCURRENTPATH, wParam, lParam);
```

### `NPPM_GETCURRENTDIRECTORY`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTDIRECTORY, wParam, lParam);
```

### `NPPM_GETFILENAME`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETFILENAME, wParam, lParam);
```

### `NPPM_GETNAMEPART`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNAMEPART, wParam, lParam);
```

### `NPPM_GETEXTPART`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETEXTPART, wParam, lParam);
```

### `NPPM_GETCURRENTWORD`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTWORD, wParam, lParam);
```

### `NPPM_GETNPPDIRECTORY`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNPPDIRECTORY, wParam, lParam);
```

### `NPPM_GETNPPFULLFILEPATH`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETNPPFULLFILEPATH, wParam, lParam);
```

### `NPPM_GETFILENAMEATCURSOR`

- **Status:** Planejada
- **Assinatura:** `(sem descrição no header)`

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETFILENAMEATCURSOR, wParam, lParam);
```

### `NPPM_GETCURRENTLINESTR`

- **Status:** Planejada
- **Assinatura:** `BOOL NPPM_GETXXXXXXXXXXXXXXXX(size_t strLen, wchar_t *str)`

Get XXX string operations.
wParam[in]: strLen is the allocated array size
lParam[out]: str is the allocated wchar_t array
The return value is TRUE when get std::wstring operation success, otherwise FALSE (allocated array size is too small)

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTLINESTR, wParam, lParam);
```

### `NPPM_GETCURRENTLINE`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETCURRENTLINE(0, 0)`

Get current line number.
wParam: 0 (not used)
lParam: 0 (not used)
return the caret current position line

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTLINE, wParam, lParam);
```

### `NPPM_GETCURRENTCOLUMN`

- **Status:** Planejada
- **Assinatura:** `int NPPM_GETCURRENTCOLUMN(0, 0)`

Get current column number.
wParam: 0 (not used)
lParam: 0 (not used)
return the caret current position column

```cpp
::SendMessage(nppData._nppHandle, NPPM_GETCURRENTCOLUMN, wParam, lParam);
```

## Notificações do Notepad++ para o plugin (`NPPN_`)

### `NPPN_READY`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_READY;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_TBMODIFICATION`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_TBMODIFICATION;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_FILEBEFORECLOSE`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFORECLOSE;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEOPENED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEOPENED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILECLOSED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILECLOSED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEBEFOREOPEN`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFOREOPEN;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEBEFORESAVE`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFORESAVE;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILESAVED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILESAVED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_SHUTDOWN`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_SHUTDOWN;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_BUFFERACTIVATED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_BUFFERACTIVATED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = activatedBufferID;

### `NPPN_LANGCHANGED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_LANGCHANGED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = currentBufferID;

### `NPPN_WORDSTYLESUPDATED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_WORDSTYLESUPDATED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = currentBufferID;

### `NPPN_SHORTCUTREMAPPED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_SHORTCUTREMAPPED;`

scnNotification->nmhdr.hwndFrom = ShortcutKeyStructurePointer;
scnNotification->nmhdr.idFrom = cmdID;
where ShortcutKeyStructurePointer is pointer of struct ShortcutKey:
struct ShortcutKey {
bool _isCtrl;
bool _isAlt;
bool _isShift;
UCHAR _key;
};

### `NPPN_FILEBEFORELOAD`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFORELOAD;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = NULL;

### `NPPN_FILELOADFAILED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILELOADFAILED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_READONLYCHANGED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_READONLYCHANGED;`

scnNotification->nmhdr.hwndFrom = bufferID;
scnNotification->nmhdr.idFrom = docStatus;
where bufferID is BufferID
docStatus can be combined by DOCSTATUS_READONLY and DOCSTATUS_BUFFERDIRTY

### `NPPN_DOCORDERCHANGED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_DOCORDERCHANGED;`

scnNotification->nmhdr.hwndFrom = newIndex;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_SNAPSHOTDIRTYFILELOADED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_SNAPSHOTDIRTYFILELOADED;`

scnNotification->nmhdr.hwndFrom = NULL;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_BEFORESHUTDOWN`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_BEFORESHUTDOWN;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_CANCELSHUTDOWN`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_CANCELSHUTDOWN;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_FILEBEFORERENAME`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFORERENAME;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILERENAMECANCEL`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILERENAMECANCEL;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILERENAMED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILERENAMED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEBEFOREDELETE`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEBEFOREDELETE;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEDELETEFAILED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEDELETEFAILED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_FILEDELETED`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_FILEDELETED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID;

### `NPPN_DARKMODECHANGED`

- **Status:** Depende do toolkit
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_DARKMODECHANGED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = 0;

### `NPPN_CMDLINEPLUGINMSG`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_CMDLINEPLUGINMSG;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = pluginMessage; //where pluginMessage is pointer of type wchar_t
User can pass arguments to plugins via command line argument using:
-pluginMessage="PLUGIN1_ARG1=V1;PLUGIN1_ARG2=V2;PLUGIN2_ARG=V;..."
The full string (wchar_t*) will be delivered to all plugins via the NPPN_CMDLINEPLUGINMSG notification. Each plugins can parse and extract the arguments relevant to itself.
To avoid the collisions among plugins, the following protocol should be followed:
1. Each plugin must use its unique namespace (its folder name in plugins directory) as a prefix for its argument names.
2. The symbol ';' must be used as the delimiter between arguments when there are 2 or more arguments in the pluginMessage string.
3. The symbol '=' must be used as delimiter between argument names and their values.
Example (via the command line):
-pluginMessage="NppExecScriptPath=C:\Program Files\Notepad++\plugins\NppExec\init.py;NppExecArg2=arg2Value;mimeToolsSettings=disable;pluginYInfo=show"
Interpretation:
- Plugin "NppExec" processes: NppExecScriptPath=C:\Program Files\Notepad++\plugins\NppExec\init.py & NppExecArg2=arg2Value
- Plugin "mimeTools" processes: mimeToolsSettings=disable
- Plugin "pluginY" processes: pluginYInfo=show

### `NPPN_EXTERNALLEXERBUFFER`

- **Status:** Planejada
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_EXTERNALLEXERBUFFER;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = BufferID; //where pluginMessage is pointer of type wchar_t

### `NPPN_GLOBALMODIFIED`

- **Status:** Planejada
- **Assinatura:** `For solving the performance issue (from v8.6.4), Notepad++ doesn't trigger SCN_MODIFIED during Replace All action anymore.`

As a result, the plugins which monitor SCN_MODIFIED should also monitor NPPN_GLOBALMODIFIED.
This notification is implemented in Notepad++ v8.6.5.
scnNotification->nmhdr.code = NPPN_GLOBALMODIFIED;
scnNotification->nmhdr.hwndFrom = BufferID;
scnNotification->nmhdr.idFrom = 0; // preserved for the future use, must be zero

### `NPPN_NATIVELANGCHANGED`

- **Status:** Planejada
- **Assinatura:** `Use NPPM_GETNATIVELANGFILENAME to get current native language file name.`

Use NPPM_GETMENUHANDLE(NPPPLUGINMENU, 0) to get submenu "Plugins" handle (HMENU)
scnNotification->nmhdr.code = NPPN_NATIVELANGCHANGED;
scnNotification->nmhdr.hwndFrom = hwndNpp
scnNotification->nmhdr.idFrom = 0; // preserved for the future use, must be zero

### `NPPN_TOOLBARICONSETCHANGED`

- **Status:** Depende do toolkit
- **Assinatura:** `scnNotification->nmhdr.code = NPPN_TOOLBARICONSETCHANGED;`

scnNotification->nmhdr.hwndFrom = hwndNpp;
scnNotification->nmhdr.idFrom = iconSetChoice;
where iconSetChoice could be 1 of 5 possible values:
0 (Fluent UI: small), 1 (Fluent UI: large), 2 (Filled Fluent UI: small), 3 (Filled Fluent UI: large) and 4 (Standard icons: small).
