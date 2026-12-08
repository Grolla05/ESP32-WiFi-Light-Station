# 02 — Guia de montagem

Este guia segue o esquemático [`Esquemático/wifi_light_station.asc`](../Esquemático/wifi_light_station.asc) ([imagem](prints/esquematico.png)). A montagem cabe numa protoboard pequena e leva uns 15 minutos.

## Lista de peças

**Tabela 1 — Peças**

| Qtd | Componente | Especificação | Observação |
| :---: | --- | --- | --- |
| 1 | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz | Qualquer DevKit de 30 ou 38 pinos |
| 1 | LDR | GL5528 ou similar, 5 mm | R1 no esquemático |
| 1 | Resistor | 10 kΩ, 1/4 W | R2: parte de baixo do divisor |
| 1 | Capacitor cerâmico | 100 nF (código 104) | C1, **opcional**: filtra ruído |
| 1 | Display OLED | SSD1306 128×64, I2C, endereço `0x3C` | 4 pinos: GND, VCC, SCL, SDA |
| — | Protoboard, jumpers macho-macho | — | — |
| 1 | Cabo USB | Com dados (não só carga) | Alimenta e grava o ESP32 |

## Passo a passo

1. **Encaixe o ESP32** atravessando o canal central da protoboard, com o conector USB para fora.
2. **Ligue os trilhos de alimentação:** jumper do pino **3V3** do ESP32 ao trilho `+` e do pino **GND** ao trilho `−`.
3. **LDR (R1):** uma perna no trilho `+` (3V3), a outra numa fileira livre. Essa fileira é o **nó LDR**.
4. **Resistor 10 kΩ (R2):** do nó LDR ao trilho `−` (GND).
5. **Capacitor 100 nF (C1, opcional):** também do nó LDR ao trilho `−`, ao lado do resistor. Cerâmico não tem polaridade.
6. **Sinal:** jumper do nó LDR ao **GPIO34** (marcado `D34` ou `34` na serigrafia; não confunda com `VP`/`VN`, que são GPIO36/39).
7. **OLED:** `VCC` → trilho `+` (3V3), `GND` → trilho `−`, `SDA` → **GPIO21**, `SCL` → **GPIO22**.
8. **Confira** a tabela abaixo e o checklist antes de ligar o USB.

## Tabela de ligações

**Tabela 2 — ESP32 ↔ componentes**

| ESP32 | Vai para | Rede no esquemático |
| --- | --- | --- |
| 3V3 | Perna 1 do LDR, VCC da OLED | `V33` |
| GPIO34 | Nó entre LDR e 10 kΩ (e C1) | `LDR` |
| GPIO21 | SDA da OLED | `SDA` |
| GPIO22 | SCL da OLED | `SCL` |
| GND | 10 kΩ, C1, GND da OLED | terra |
| USB / VIN | Cabo USB (5 V) | `+5V` |

## Checklist antes de ligar

- [ ] O LDR está no **3V3**, não no 5V/VIN (5 V no GPIO34 danifica o ESP32).
- [ ] O sinal está no **GPIO34** (ADC1), não num pino do ADC2 (GPIO0, 2, 4, 12–15, 25–27).
- [ ] VCC e GND da OLED não estão invertidos.
- [ ] Nenhum jumper encosta em fileira errada (puxe levemente cada um).
- [ ] `secrets.h` criado com o Wi-Fi 2,4 GHz (ver [05](05-build-e-ambiente.md)).

## Primeiro teste

1. Grave o firmware e abra o Monitor Serial a 115200 baud.
2. A OLED mostra a porcentagem e "conectando Wi-Fi..."; depois aparece o IP.
3. Cubra o LDR com o dedo: a porcentagem deve cair em ~1 s.
4. Abra `http://luz.local` no celular (mesma rede). Se não abrir, use o IP da OLED.
5. Calibre: cubra o sensor → **Marcar escuro**; aponte para a luz mais forte → **Marcar claro**.
