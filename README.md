# Quill para Linux

Editor de texto e código para Linux. A referência de recursos é o Notepad++.

## Estado

- SDK de plugins: em andamento (`sdk/`).
- Aplicativo: ainda não começou. A lista de recursos está em `docs/PARITY.md`.

## Estrutura

- `sdk/`: SDK de plugins (cabeçalhos, exemplo, testes, documentação).
- `docs/PARITY.md`: lista de recursos a implementar, com status.
- `NOTICE.md`: avisos de licença de terceiros.

## Compilar e testar

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Requisitos: CMake 3.21 ou mais novo, e um compilador com C++17.

## Licença

GNU GPL v3. Veja `LICENSE`.
