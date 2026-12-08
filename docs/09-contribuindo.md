# 09 — Contribuindo

## Fluxo de trabalho

1. Crie um branch a partir da `main`: `git switch -c feat/historico-grafico`.
2. Faça a mudança. Lógica nova vai para `.h/.cpp` puro com teste em `tests/`.
3. Rode `mingw32-make -C tests` (Windows) ou `make -C tests` até ficar verde.
4. Se mexeu no hardware, atualize `Esquemático/wifi_light_station.asc` e regenere o PNG com `tools/asc_render.py` (zero erros e avisos).
5. Abra um pull request; o template ([`.github/PULL_REQUEST_TEMPLATE.md`](../.github/PULL_REQUEST_TEMPLATE.md)) já traz as seções.
6. Espere o CI ficar verde antes do merge.

## Convenções

- Código, comentários, página e documentação em **português (pt-BR)**.
- Textos da OLED e do `.asc` em **ASCII** (sem acento): a fonte da OLED e o LTspice não mostram acentos direito.
- Nada de `delay()` no `loop()` com rede ativa; use `millis()`.
- ADC só em ADC1 (GPIO32–39). Evite os pinos de boot 0, 2, 12 e 15.
- `secrets.h` nunca é versionado.

## Checklist do pull request

- [ ] `make -C tests` passa
- [ ] Sketch compila (CI ou Arduino IDE, placa ESP32 Dev Module)
- [ ] Testado na placa real (ou marcado como pendente)
- [ ] Esquemático `.asc` e `docs/prints/esquematico.png` atualizados se o hardware mudou
- [ ] README / `docs/` atualizados
- [ ] `secrets.h` **não** versionado
