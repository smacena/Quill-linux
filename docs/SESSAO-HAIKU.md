# Instrução para a sessão com Haiku (só o básico)

> Isto é INSTRUÇÃO, não lista de pendências. A única lista é [`COBERTURA.md`](COBERTURA.md).

Você só faz o que está abaixo, 19 comandos de menu. Não decide resultado esperado: ele está escrito aqui, tirado do comportamento
do Notepad++. Leia o `CLAUDE.md` antes. **Não compile nem teste aqui: o CI faz isso.**

## Regras que não se negociam
1. Não mude código do produto (`app/src/*.cpp` fora do arquivo de testes), nem o CI, nem `tools/gen_cobertura.py`.
2. Escreva os testes SÓ em `app/src/SelfTest.cpp`, dentro do bloco `rw` (logo antes da linha que contém
   `std::printf("[info] comandos com resultado verificado`), no estilo do molde abaixo.
3. Se um teste novo FALHAR no CI: NÃO mude o resultado esperado para fazê-lo passar e NÃO conserte o produto. Tire esse teste do commit,
   anote o IDM e o que o CI mostrou, e avise o dono: pode ser defeito, e isso é trabalho do modelo forte.
4. Um commit só com todos os testes que passaram. Mensagem sem a expressão de pular CI. `git pull --rebase` antes de empurrar.
5. Leia só o fim do log do CI (há, no fim de um CI vermelho, a lista exata dos testes que falharam).
6. Terminou o CI verde? Pare. Não comece nada novo.

## Os 19 comandos e o resultado esperado
Abra 10 documentos antes (`while (tw.documentCount() < 10) tw.newDocument();`) e use `tw.activateIndex(n)` / `tw.activeIndex()`.

| IDM | Parte de | Esperado depois do comando |
|---|---|---|
| IDM_VIEW_TAB1 ... IDM_VIEW_TAB9 (9 comandos) | aba 9 | aba ativa = 0 ... 8 (TABk -> k-1) |
| IDM_VIEW_TAB_START | aba 5 | aba ativa = 0 |
| IDM_VIEW_TAB_END | aba 5 | aba ativa = 9 |
| IDM_VIEW_TAB_NEXT | aba 3 | aba ativa = 4 |
| IDM_VIEW_TAB_PREV | aba 3 | aba ativa = 2 |
| IDM_VIEW_GOTO_START (Move to Start) | aba 4 | a mesma aba (texto "marca") passa a ser a 0 |
| IDM_VIEW_GOTO_END (Move to End) | aba 4 | a aba "marca" passa a ser a 9 |
| IDM_VIEW_TAB_MOVEFORWARD | aba 4 | a aba "marca" passa a ser a 5 |
| IDM_VIEW_TAB_MOVEBACKWARD | aba 4 | a aba "marca" passa a ser a 3 |
| IDM_VIEW_TAB_SPACE (Show Space and Tab) | desligado | `SCI_GETVIEWWS != 0`; disparar de novo volta a 0 |
| IDM_VIEW_EOL (Show End of Line) | desligado | `SCI_GETVIEWEOL != 0`; disparar de novo volta a 0 |

## Molde (copie o estilo; ajuste só IDM, aba de partida, aba esperada e o texto do nome)
```cpp
{   // Navegação entre abas
    MainWindow tw;
    while (tw.documentCount() < 10) tw.newDocument();
    auto vai = [&](int idm, int daAba, int esperada, const char* nome) {
        QAction* a = tw.idmAction(idm);
        if (!a) { check(false, nome); return; }
        tw.activateIndex(daAba);
        a->trigger();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        const bool ok = tw.activeIndex() == esperada;
        check(ok, nome);
        if (ok) g_cobA.insert(idm);
    };
    vai(IDM_VIEW_TAB1, 9, 0, "comando: vai para a 1ª aba");
    // ... um vai(...) por linha da tabela
    tw.markAllSavedForTests();
}
```
Para "Move to Start/End/Forward/Backward": antes de disparar, `tw.activateIndex(4); tw.currentEditor()->send(SCI_SETTEXT, 0, reinterpret_cast<intptr_t>("marca"));`
e depois confira `tw.activeIndex() == esperada && textOf(tw.currentEditor()) == "marca"`. Cada caso usa uma `MainWindow` nova.
Para Show Space/Tab e Show EOL use o lambda `estado(idm, nome, [&]() { return e->send(SCI_GETVIEWWS, 0, 0) != 0; })` que já existe no bloco `rw`
(duas chamadas: liga e desliga).

Ao passar no CI, o `COBERTURA.md` passa a contar esses comandos em (a) sozinho; não edite o arquivo.
