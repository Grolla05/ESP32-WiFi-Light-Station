# 05 — Build e ambiente

## Arduino IDE

1. **Core ESP32:** em *Arquivo → Preferências → URLs adicionais*, adicione `https://espressif.github.io/arduino-esp32/package_esp32_index.json`. Depois, em *Gerenciador de Placas*, instale **esp32** da Espressif, versão **3.x** (o CI usa **3.1.1**).
2. **Bibliotecas** (*Gerenciador de Bibliotecas*), nas versões testadas da Tabela 1.
3. **Placa:** *Ferramentas → Placa → ESP32 Dev Module*; porta COM do seu ESP32. Partição padrão serve.

**Tabela 1 — Bibliotecas (de `sketch_wifi_light_station/sketch.yaml`)**

| Biblioteca | Versão | Para quê |
| --- | --- | --- |
| Adafruit GFX Library | 1.11.11 | Desenho na OLED |
| Adafruit SSD1306 | 2.5.13 | Driver da OLED |
| Adafruit BusIO | 1.16.2 | Dependência das Adafruit |
| `WiFi`, `WebServer`, `ESPmDNS`, `Preferences` | do core | Rede, página, mDNS e flash |

## Credenciais (`secrets.h`)

```bash
cp sketch_wifi_light_station/secrets_example.h sketch_wifi_light_station/secrets.h
```

Edite `WIFI_SSID` e `WIFI_SENHA` (rede **2,4 GHz**; o ESP32 não conecta em 5 GHz). O arquivo está no `.gitignore` e **nunca** deve ir para o GitHub: o repositório é público.

## Gravar

Abra `sketch_wifi_light_station/sketch_wifi_light_station.ino` e clique em **Upload** (`Ctrl+U`). Se a gravação não começar, segure o botão **BOOT** do ESP32 até aparecer "Connecting...". Abra o Monitor Serial a **115200** para ver o endereço:

```
Conectado: http://192.168.0.42  (http://luz.local)
```

## Linha de comando (`arduino-cli`)

O mesmo build do CI, com core e bibliotecas fixados pelo perfil `ci` do `sketch.yaml`:

```bash
arduino-cli compile --profile ci sketch_wifi_light_station
arduino-cli upload -p COM5 --profile ci sketch_wifi_light_station   # troque a porta
```

## Ferramentas do repositório

| Script | Uso |
| --- | --- |
| `tools/asc_render.py` | Renderiza o esquemático em PNG e aponta problemas de desenho (Python 3 + Pillow) |
| `tools/mock_telas.py` | Gera as ilustrações `docs/prints/oled.png` e `docs/prints/pagina_web.png` |
