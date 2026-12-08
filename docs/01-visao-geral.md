# 01 — Visão geral

## Objetivo

Saber, de qualquer celular da casa, **quanta luz tem num ambiente** — e ver o mesmo valor numa telinha ao lado do sensor. O projeto é o primeiro da série **ESP32 Projects** e serve de introdução à parte de rede do ESP32: conectar no Wi-Fi, hospedar uma página, responder JSON e ser encontrado pelo nome.

## O que ela faz

- Lê um **LDR** (resistor que muda com a luz) a cada 100 ms.
- Tira a **média das últimas 10 leituras** para o valor não ficar pulando.
- Converte a tensão em **porcentagem de 0 a 100 %** usando dois pontos de calibração (escuro e claro).
- Classifica em faixas: **Escuro** (< 10 %), **Penumbra** (< 30 %), **Ambiente** (< 60 %), **Claro** (< 85 %) e **Muito claro**.
- Mostra porcentagem, faixa, barra e IP na **OLED**.
- Serve uma **página web** em `http://luz.local` que se atualiza a cada segundo, com botões de calibração.

> **Importante:** um LDR não mede lux de verdade. O valor depende do modelo do sensor, da temperatura e do envelhecimento. Por isso a estação trabalha com **porcentagem relativa** e permite calibrar no ambiente real.

## Como funciona, em alto nível

A Figura 1 mostra o caminho do dado, da luz até o navegador.

**Figura 1 — Fluxo de dados**

```mermaid
flowchart LR
    L[Luz] --> LDR[LDR + 10k<br/>divisor de tensão]
    LDR -->|0 a 3,2 V| ADC[GPIO34 / ADC1<br/>analogReadMilliVolts]
    ADC -->|mV a cada 100 ms| MM[Média móvel<br/>10 amostras]
    MM --> PCT[Calibração 2 pontos<br/>mV → %]
    PCT --> OLED[OLED SSD1306<br/>% + nível + barra]
    PCT --> API["/api/lux<br/>JSON"]
    API -->|fetch a cada 1 s| WEB[Página web<br/>http://luz.local]
    WEB -->|POST /api/calibrar| CAL[(Preferences<br/>flash)]
    CAL --> PCT
```

## Por que estas escolhas

| Escolha | Motivo |
| --- | --- |
| GPIO34 | É do **ADC1**. O ADC2 do ESP32 para de funcionar com o Wi-Fi ligado. |
| `analogReadMilliVolts()` | Aplica a calibração de fábrica do ADC (o ADC do ESP32 não é linear). |
| Média de 10 amostras a cada 100 ms | Janela de 1 s, igual ao intervalo da página: suave e sem atraso perceptível. |
| `fetch` + JSON em vez de recarregar a página | Só os números trafegam; a página não pisca. |
| Sem WebSocket | Para um valor por segundo, polling HTTP é mais simples e suficiente. |
| mDNS (`luz.local`) | Ninguém precisa descobrir o IP que o roteador deu. |
