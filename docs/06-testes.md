# 06 — Testes

A lógica de `luz.h/.cpp` não depende do Arduino, então roda no PC com o framework **Unity** (vendorizado em `tests/vendor/unity/`, sem baixar nada).

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

O `Makefile` compila cada `tests/test_*.cpp` junto com todos os `.cpp` do sketch (`-std=c++17 -Wall -Wextra -Werror`), roda um por um e para no primeiro que falhar. Saída esperada: `Todos os testes passaram.`

## O que é testado

**Tabela 1 — Suíte (25 testes)**

| Arquivo | Testes | O que cobre |
| --- | :---: | --- |
| `test_media_movel.cpp` | 8 | Buffer vazio e parcial, descarte da amostra mais antiga, pico suavizado, 100 mil voltas sem deriva, valores máximos sem estouro, limites da janela, `limpa()` |
| `test_calibracao.cpp` | 11 | Reta de 2 pontos, saturação, divisor invertido, calibração inválida caindo no padrão, faixa mínima de 100 mV, parsing de `ponto=`, rejeição sem alterar o estado, reset, níveis e largura da barra |
| `test_json.cpp` | 6 | JSON exato da `/api/lux`, extremos (`uptime` no limite do `uint32_t`), buffer pequeno/nulo, pior caso cabendo nos 192 bytes do firmware, chaves e aspas balanceadas |

O que **não** é testado no PC (teste manual na placa): leitura real do ADC, Wi-Fi, mDNS, servidor HTTP, `Preferences` e OLED.

## CI

O GitHub Actions ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)) roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests` no Ubuntu.
2. **Compilar firmware (ESP32):** copia `secrets_example.h` para `secrets.h` e roda `arduino-cli compile --profile ci`, com cache do core.

O badge do README mostra o resultado do último run.

## Como adicionar um teste

1. Coloque a lógica nova em `luz.h/.cpp` (ou num novo `.h/.cpp` no sketch), sem `Arduino.h`, recebendo tempo e leituras como parâmetro.
2. Crie a função `static void test_algo()` no `test_*.cpp` certo (ou um arquivo novo `tests/test_<tema>.cpp` com `main()` e `UNITY_BEGIN/END`).
3. Registre com `RUN_TEST(test_algo);` e rode `mingw32-make -C tests`.
