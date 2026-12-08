# 04 — Arquitetura do firmware

O firmware segue a regra da série ESP32 Projects: **toda decisão fica em C++ puro, sem `Arduino.h`**, e o `.ino` só cuida de hardware, rede e desenho. Assim a lógica roda e é testada no PC (ver [06](06-testes.md)).

## Módulos

**Tabela 1 — Arquivos do sketch**

| Arquivo | Papel | Usa Arduino? |
| --- | --- | :---: |
| [`luz.h`](../sketch_wifi_light_station/luz.h) / [`luz.cpp`](../sketch_wifi_light_station/luz.cpp) | Média móvel, calibração, níveis, barra e JSON | Não |
| [`sketch_wifi_light_station.ino`](../sketch_wifi_light_station/sketch_wifi_light_station.ino) | ADC, Wi-Fi, mDNS, WebServer, Preferences, OLED, página HTML | Sim |
| `secrets.h` (não versionado) | SSID e senha do Wi-Fi | — |

### `luz.h` — o que cada peça faz

| Peça | Descrição |
| --- | --- |
| `class MediaMovel` | Buffer circular de até 32 amostras (`uint16_t`), soma acumulada em `uint32_t`. Antes de encher, a média usa só as amostras recebidas. |
| `struct Calibracao` | `escuro_mV` (0 %) e `claro_mV` (100 %). Padrão: `{100, 3000}`. |
| `calibracaoValida()` | Exige pelo menos `CALIBRACAO_FAIXA_MIN_MV` (100 mV) entre os pontos. |
| `paraPercentual()` | Reta dos dois pontos, saturada em 0–100 %. Aceita divisor invertido. Calibração inválida cai no padrão. |
| `interpretaPonto()` | Converte o parâmetro `ponto=` (`escuro`, `claro`, `reset`) em enum. |
| `aplicaCalibracao()` | Aplica um ponto novo com a leitura atual; recusa sem alterar o estado se ficaria inválido. |
| `classifica()` / `nomeNivel()` | Faixas Escuro / Penumbra / Ambiente / Claro / Muito claro (texto ASCII para a OLED). |
| `larguraBarra()` | Pixels da barra da OLED, arredondado e saturado. |
| `montaJson()` | Escreve o JSON da `/api/lux` com `snprintf`; retorna -1 se o buffer não couber. |

## Laço principal

Nada usa `delay()`: cada tarefa roda quando chega a sua hora, medida com `millis()`.

**Figura 1 — `loop()`**

```mermaid
flowchart TD
    A[loop] --> B[garantirWiFi]
    B --> C{servidor iniciado?}
    C -- sim --> D[server.handleClient]
    C -- não --> E
    D --> E{passou 100 ms?}
    E -- sim --> F[amostrar: analogReadMilliVolts → MediaMovel]
    E -- não --> G
    F --> G{passou 250 ms?}
    G -- sim --> H[desenhar OLED]
    G -- não --> A
    H --> A
```

`garantirWiFi()` tenta reconectar a cada 10 s sem bloquear. Na transição para conectado, inicia o `WebServer` (uma vez só) e refaz o mDNS (`MDNS.end()` + `MDNS.begin("luz")` + serviço `http` na porta 80), porque o mDNS perde o registro quando o Wi-Fi cai.

## Rotas HTTP

**Tabela 2 — Rotas**

| Rota | Método | Resposta |
| --- | :---: | --- |
| `/` | GET | Página HTML guardada na flash (`PROGMEM`, `R"rawliteral(...)"`) |
| `/api/lux` | GET | JSON (abaixo), com `Cache-Control: no-store` |
| `/api/calibrar?ponto=escuro` | POST | Média atual vira 0 %; `200 {"ok":true}` ou `400 {"ok":false}` |
| `/api/calibrar?ponto=claro` | POST | Média atual vira 100 % |
| `/api/calibrar?ponto=reset` | POST | Volta ao padrão `{100, 3000}` |
| outra | — | `404` |

Exemplo de resposta da `/api/lux`:

```json
{"percentual":57.3,"nivel":"Ambiente","media_mv":1763,"bruto_mv":1770,
 "calibracao":{"escuro_mv":100,"claro_mv":3000},"uptime_ms":123456,"rssi":-61}
```

A calibração aceita é gravada com `Preferences` (namespace `luz`, chaves `escuro` e `claro`) e lida de volta no `setup()`.

## Página web

A página não usa bibliotecas externas (funciona sem internet). Um `setInterval` chama `fetch('/api/lux')` a cada 1 s e atualiza os campos; se a requisição falhar, o cartão fica esmaecido com "sem conexão com a estação". Os botões fazem `POST` em `/api/calibrar` e mostram se a calibração foi salva.

## OLED

`desenhar()` (a cada 250 ms): título e nível na linha de cima (fonte 1), porcentagem grande (fonte 3), barra com moldura de 128 × 9 px e o IP (ou "conectando Wi-Fi...") na última linha. Se a OLED não responder no `setup()`, a estação continua servindo a página.
