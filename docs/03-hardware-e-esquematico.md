# 03 — Hardware e esquemático

O esquemático está em [`Esquemático/wifi_light_station.asc`](../Esquemático/wifi_light_station.asc) e a Figura 1 mostra como ele fica. O desenho é dividido em quatro módulos, da esquerda para a direita, ligados por **rótulos de rede**: mesmo nome (`LDR`, `SDA`, `SCL`, `V33`, `+5V`) significa mesmo fio.

**Figura 1 — Esquemático**

![Esquemático](prints/esquematico.png)

## Módulo 1 — Alimentação

`V1` (5 V) representa o cabo USB e **só existe na simulação**. Na bancada o ESP32 é alimentado pelo USB e o regulador da própria placa gera os 3,3 V (`V33`) que alimentam o LDR e a OLED.

## Módulo 2 — Sensor LDR

Um **LDR** é um resistor cuja resistência cai quando recebe luz: alguns MΩ no escuro, centenas de Ω no sol. Sozinho ele não gera tensão, então é montado num **divisor de tensão** com um resistor fixo de 10 kΩ:

```
3V3 ── R1 (LDR) ──┬── GPIO34
                  │
                 R2 10k   C1 100n (opcional)
                  │        │
                 GND      GND
```

A tensão no nó é:

```
V(LDR) = 3,3 V × 10k / (R_LDR + 10k)
```

**Tabela 1 — Tensão esperada no GPIO34**

| Situação | R_LDR (GL5528) | V(LDR) |
| --- | ---: | ---: |
| Sol direto | 200 Ω | 3,24 V |
| Luz forte | 1 kΩ | 3,00 V |
| Sala iluminada | 5 kΩ | 2,20 V |
| Ambiente | 10 kΩ | 1,65 V |
| Penumbra | 50 kΩ | 0,55 V |
| Quase escuro | 200 kΩ | 0,16 V |
| Escuro | 1 MΩ | 0,03 V |

**Por que 10 kΩ?** É próximo da resistência do LDR em luz ambiente, o que coloca a faixa mais usada no meio da escala do ADC, onde ele é mais preciso.

**Por que C1?** O rádio Wi-Fi gera picos de consumo que aparecem como ruído na leitura. 100 nF com 10 kΩ formam um filtro passa-baixa de ~160 Hz, bem acima da velocidade com que a luz muda.

## Módulo 3 — ESP32

O símbolo `ESP32_LUZ.asy` mostra só os pinos usados:

| Pino | Uso | Por quê |
| --- | --- | --- |
| GPIO34 | Entrada analógica (`LDR`) | ADC1 (funciona com Wi-Fi); só entrada, não precisa de saída |
| GPIO21 / GPIO22 | I2C (`SDA` / `SCL`) | Pinos I2C padrão do ESP32 |
| VIN / 3V3 / GND | Alimentação | — |

O firmware usa **atenuação de 11 dB** no ADC, o que permite ler até ~3,1 V. Acima disso a leitura satura, o que só acontece com luz muito forte e vira 100 %.

## Módulo 4 — OLED

Display SSD1306 128×64 no barramento I2C, endereço `0x3C`, alimentado em 3,3 V. A maioria dos módulos já tem resistores de pull-up em SDA/SCL; se o seu não tiver, adicione 4,7 kΩ de cada linha ao 3V3.

## Abrir e simular no LTspice

1. Mantenha **todos** os arquivos de `Esquemático/` juntos: `wifi_light_station.asc`, `ESP32_LUZ.asy`, `OLED_I2C.asy` e `modelos_simulacao.lib`.
2. Abra o `.asc` no LTspice e clique em **Run**.
3. A simulação usa `.op` com `.step param RLDR list 200 1k 5k 10k 50k 200k 1Meg`: o LDR é trocado por um resistor de valor `{RLDR}` e varrido do sol ao escuro.
4. Em **View → SPICE Output Log** ou passando o mouse no nó `LDR`, confira que `V(ldr)` acompanha a Tabela 1.

Os blocos do ESP32 e da OLED usam **modelos simplificados** (`modelos_simulacao.lib`): o ESP32 é um regulador de 3,3 V com entradas de alta impedância e a OLED é uma carga com pull-ups. Eles servem para o circuito "fechar" na simulação, não representam o chip real.

## Conferir o desenho sem o LTspice

```bash
python tools/asc_render.py "Esquemático/wifi_light_station.asc" -o docs/prints/esquematico.png
```

O script desenha o esquemático em PNG e aponta fios soltos, diagonais, símbolos e textos sobrepostos.
