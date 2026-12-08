<div align="center">

# 💡 Estação de Luminosidade Wi-Fi

**Um ESP32 com LDR que mede a luz do ambiente, mostra o valor numa OLED e serve uma página web ao vivo em `http://luz.local`**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![CI](https://github.com/Grolla05/ESP32-WiFi-Light-Station/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-WiFi-Light-Station/actions/workflows/ci.yml)

</div>

---

> **Status:** 🟡 software pronto. Firmware, esquemático e **25 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Limitações](#️-segurança-e-limitações).

## 📋 Descrição

A **Estação de Luminosidade Wi-Fi** é o primeiro passo da série de projetos com ESP32: um **LDR** em divisor de tensão com um resistor de 10 kΩ é lido pelo ADC no **GPIO34**, o valor passa por uma **média móvel de 10 amostras** e vira uma porcentagem de 0 a 100 %. O resultado aparece numa OLED SSD1306 (número grande, faixa como "Penumbra" ou "Claro" e uma barra) e numa **página web embutida no próprio ESP32**, que se atualiza sozinha a cada segundo buscando o JSON da rota `/api/lux`.

A página é encontrada pelo nome **`http://luz.local`** graças ao **mDNS**, sem precisar descobrir o IP. Como o LDR não mede lux de verdade, a estação trabalha com **porcentagem relativa** e oferece uma **calibração de 2 pontos** pela própria página: cubra o sensor e marque "escuro", aponte para a luz e marque "claro". A calibração fica salva na flash e sobrevive a reinícios.

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | LDR | GL5528 ou similar (5 mm) |
| 1x | Resistor 10 kΩ | Parte de baixo do divisor (GPIO34 → GND) |
| 1x | Capacitor 100 nF *(opcional)* | Em paralelo com o 10 kΩ, filtra ruído do Wi-Fi |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 2x | Resistores 4,7 kΩ *(opcional)* | Pull-up de SDA/SCL (muitos módulos já trazem) |
| — | Protoboard, jumpers, cabo USB | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── 3V3    → LDR → GPIO34 → 10 kΩ → GND   (divisor: mais luz = mais tensão)
├── GPIO34 ← nó do divisor  [ADC1_CH6, só entrada, 100 nF opcional ao GND]
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED
├── GND    → GND comum (divisor e OLED)
└── USB    → alimentação 5 V
```

> **Por que GPIO34?** O ESP32 tem dois conversores: o **ADC2 para de funcionar quando o Wi-Fi está ligado**. O GPIO34 é do ADC1, então a leitura continua valendo com a página no ar.

---

## 🖼️ Esquemático

O arquivo `Esquemático/wifi_light_station.asc` abre no **LTspice** e traz o esquema dividido em módulos (alimentação, sensor LDR, ESP32, OLED), ligados por rótulos de rede (`LDR`, `SDA`, `SCL`, `V33`: mesmo nome = mesmo fio), com uma legenda "COMO MONTAR" na própria folha. O ESP32 e a OLED são símbolos próprios (`ESP32_LUZ.asy`, `OLED_I2C.asy`) e a simulação usa modelos simplificados (`modelos_simulacao.lib`); **mantenha todos esses arquivos na mesma pasta** `Esquemático/`.

A simulação faz um `.step` na resistência do LDR, de pleno sol (200 Ω) a escuro (1 MΩ), e o `.op` mostra a tensão no nó `LDR`: de ~3,2 V a ~0,03 V. É a mesma faixa que o firmware converte em porcentagem.

Coloque as fotos e capturas do projeto em `circuit_images/` (por exemplo `image_simulador.png` e `Circuito_real.jpg`).

---

## 🌐 Página e API

| Rota | Método | Resposta |
|---|:---:|---|
| `/` | GET | Página HTML embutida (sem internet nem bibliotecas externas) |
| `/api/lux` | GET | JSON com a leitura atual (exemplo abaixo) |
| `/api/calibrar?ponto=escuro` | POST | Usa a média atual como 0 % |
| `/api/calibrar?ponto=claro` | POST | Usa a média atual como 100 % |
| `/api/calibrar?ponto=reset` | POST | Volta à calibração padrão (100 mV / 3000 mV) |

```json
{"percentual":57.3,"nivel":"Ambiente","media_mv":1763,"bruto_mv":1770,
 "calibracao":{"escuro_mv":100,"claro_mv":3000},"uptime_ms":123456,"rssi":-61}
```

A calibração é recusada (HTTP 400) se os pontos escuro e claro ficarem a menos de **100 mV** um do outro, para a reta não ficar sem sentido.

| Faixa | Nível |
|:---:|---|
| < 10 % | Escuro |
| 10–30 % | Penumbra |
| 30–60 % | Ambiente |
| 60–85 % | Claro |
| ≥ 85 % | Muito claro |

---

## 💻 Como Funciona

### Leitura e média móvel

A cada **100 ms** o firmware lê o pino com `analogReadMilliVolts()`, que já aplica a calibração de fábrica do ADC gravada no eFuse (o ADC do ESP32 não é linear, então o valor cru de `analogRead()` engana). A amostra entra num **buffer circular de 10 posições**: a média cobre o último segundo e suaviza picos de ruído. Enquanto o buffer não enche, a média usa só as amostras recebidas, para não começar puxada para zero.

### Conversão para porcentagem (2 pontos)

```cpp
pct = (mV - escuro_mV) * 100 / (claro_mV - escuro_mV);   // saturado em 0..100
```

A conta funciona também com o divisor invertido (LDR embaixo, `escuro_mV > claro_mV`). Calibração inválida cai no padrão de fábrica.

### Rede sem travar o loop

O Wi-Fi reconecta sozinho a cada 10 s sem bloquear; quando a conexão volta, o servidor HTTP é iniciado (uma vez) e o mDNS é refeito. `server.handleClient()` roda em toda volta do `loop()` e nada usa `delay()`, então a página responde enquanto a OLED é redesenhada a cada 250 ms.

Toda a lógica (média móvel, calibração, níveis, barra e montagem do JSON) está em `luz.h/.cpp`, em C++ puro e **sem `Arduino.h`**; o `.ino` só lê o ADC, serve as rotas e desenha.

---

## 🧪 Testes e CI

A lógica roda no PC, sem placa, com o framework **Unity** vendorizado em `tests/vendor/`:

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `tests/test_media_movel.cpp` | 8 | Buffer vazio e parcial, descarte da amostra mais antiga, pico suavizado, 100 mil voltas sem deriva, valores máximos sem estouro, limites da janela, `limpa()` |
| `tests/test_calibracao.cpp` | 11 | Reta de 2 pontos, saturação, divisor invertido, calibração inválida caindo no padrão, faixa mínima de 100 mV, parsing de `ponto=`, rejeição sem alterar o estado, reset, níveis e largura da barra da OLED |
| `tests/test_json.cpp` | 6 | JSON exato da `/api/lux`, extremos (`uptime` no limite do `uint32_t`), buffer pequeno/nulo, pior caso cabendo no buffer de 192 bytes do firmware, chaves e aspas balanceadas |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_wifi_light_station/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
wifi_light_station/
├── README.md                          # Esta documentação
├── post_linkedin.txt                  # Rascunho de post
├── .gitignore                         # Ignora secrets.h e artefatos de teste
├── .github/
│   ├── workflows/ci.yml               # Testes + compilação do firmware
│   └── PULL_REQUEST_TEMPLATE.md
├── Esquemático/
│   ├── wifi_light_station.asc         # Esquema (LTspice)
│   ├── ESP32_LUZ.asy, OLED_I2C.asy    # Símbolos do ESP32 e da OLED
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_wifi_light_station/
│   ├── sketch_wifi_light_station.ino  # Firmware (ADC, rede, página e OLED)
│   ├── luz.h / .cpp                   # Média móvel, calibração e JSON (C++ puro)
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   ├── secrets_example.h              # Modelo das credenciais (versionado)
│   └── secrets.h                      # Suas credenciais (NÃO versionado)
├── tests/
│   ├── test_media_movel.cpp, test_calibracao.cpp, test_json.cpp
│   ├── vendor/unity/                  # Unity (single-file)
│   └── Makefile
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Instale o suporte ao ESP32** na Arduino IDE (Gerenciador de Placas → `esp32` da Espressif, versão 3.x).
2. **Instale as bibliotecas** pelo Gerenciador de Bibliotecas: `Adafruit GFX Library`, `Adafruit SSD1306` e `Adafruit BusIO`. `WiFi`, `WebServer`, `ESPmDNS` e `Preferences` já vêm com o core. As versões testadas estão em `sketch_wifi_light_station/sketch.yaml`.
3. **Monte o circuito** conforme a pinagem.
4. **Preencha as credenciais:** copie `sketch_wifi_light_station/secrets_example.h` para `secrets.h` (mesma pasta) e informe o Wi-Fi 2,4 GHz. Esse arquivo está no `.gitignore`; **nunca** suba-o para o GitHub.
5. **Abra o sketch:** `sketch_wifi_light_station/sketch_wifi_light_station.ino`.
6. **Selecione a placa:** `Tools → Board → ESP32 Dev Module` e a porta COM.
7. **Faça upload** (`Ctrl+U`).
8. **Teste:** a OLED mostra a porcentagem e "conectando Wi-Fi..."; depois aparece o IP. Abra `http://luz.local` (ou o IP) no celular ou no PC da mesma rede, cubra o LDR com o dedo e veja o valor cair.
9. **Calibre:** cubra o sensor e clique em *Marcar escuro*; aponte para a luz mais forte do ambiente e clique em *Marcar claro*.

---

## ⚠️ Segurança e Limitações

* **Não é luxímetro:** o LDR dá um valor relativo, que muda com o modelo do sensor, a temperatura e o envelhecimento. Use a porcentagem para comparar, não como medida absoluta.
* **Página aberta na rede:** qualquer dispositivo da mesma rede pode ver a leitura e mudar a calibração. Não há senha; não exponha a estação na internet.
* **mDNS:** `luz.local` funciona em Windows 10/11, macOS, iOS e Linux com Avahi; alguns Androids antigos não resolvem `.local`. Nesse caso use o IP mostrado na OLED.
* **Faixa do ADC:** com atenuação de 11 dB o ESP32 lê até ~3,1 V; muita luz satura em 100 %, o que é esperado.
* **Credenciais:** a senha do Wi-Fi fica só em `secrets.h`. O repositório é público.
* **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.

---

## 🔧 Personalização

* **Nome na rede:** `MDNS_NOME` (padrão `luz` → `http://luz.local`).
* **Janela da média:** `JANELA_MEDIA` (até 32) e intervalo `AMOSTRA_MS`.
* **Faixas de nível:** `classifica()` em `luz.cpp`.
* **Calibração padrão e faixa mínima:** `CALIBRACAO_PADRAO` e `CALIBRACAO_FAIXA_MIN_MV` (em `luz.h`).
* **Endereço da OLED:** `OLED_ENDERECO` (`0x3C` ou `0x3D`).
* **Pinos:** `PIN_LDR` (use só GPIO32–39), `PIN_SDA`, `PIN_SCL`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** histórico do dia em gráfico na página e envio para MQTT (projetos seguintes da série).

*Desenvolvido por Felipe Grolla*
