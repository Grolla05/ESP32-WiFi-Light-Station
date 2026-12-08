<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático da Estação de Luminosidade Wi-Fi" width="720">

# Estação de Luminosidade Wi-Fi

**Mede a luz do ambiente com um LDR e mostra o valor numa OLED e numa página web ao vivo em `http://luz.local`, servida pelo próprio ESP32.**

[![CI](https://github.com/Grolla05/ESP32-WiFi-Light-Station/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-WiFi-Light-Station/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/wifi_light_station.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

A **Estação de Luminosidade Wi-Fi** lê um LDR pelo ADC do ESP32, suaviza a leitura com uma média móvel e transforma o resultado em uma porcentagem de 0 a 100 %. Esse valor aparece numa tela OLED e numa página web hospedada no próprio ESP32, que você abre no celular pelo nome `luz.local`, sem descobrir o IP. É o projeto #1 do roadmap **ESP32 Projects** e apresenta a base de rede usada nos seguintes: `WiFi`, `WebServer`, mDNS e uma API JSON.

## 📸 Telas

| Esquemático (LTspice) | Página web (`http://luz.local`) |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Página web da estação](docs/prints/pagina_web.png) |
| **Tela OLED** | |
| ![Tela OLED com porcentagem, nível e barra](docs/prints/oled.png) | |

> Todos os prints estão em [docs/prints/](docs/prints/). A página web e a OLED são ilustrações geradas por [tools/mock_telas.py](tools/mock_telas.py) com valores de exemplo. Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- LDR no **GPIO34 (ADC1)**, que continua funcionando com o Wi-Fi ligado, lido com `analogReadMilliVolts()` (calibração de fábrica do ADC)
- **Média móvel** de 10 amostras (janela de 1 s) num buffer circular
- **Calibração de 2 pontos** pela própria página (escuro = 0 %, claro = 100 %), salva na flash com `Preferences`
- Página HTML embutida que busca a API `/api/lux` (JSON) a cada 1 s, sem bibliotecas externas
- **mDNS**: acesso por `http://luz.local`, refeito sozinho a cada reconexão do Wi-Fi
- Lógica em C++ puro com **25 testes Unity** e CI que compila o firmware para ESP32 a cada push

## 🚀 Começar

**Montar:** são só um LDR, um resistor de 10 kΩ e a OLED na protoboard. O passo a passo está em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** copie `sketch_wifi_light_station/secrets_example.h` para `secrets.h`, abra `sketch_wifi_light_station/sketch_wifi_light_station.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
