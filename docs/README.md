# Documentação da Estação de Luminosidade Wi-Fi

Bem-vindo à documentação completa da **Estação de Luminosidade Wi-Fi**, um ESP32 que mede a luz do ambiente com um LDR e mostra o valor numa OLED e numa página web. Ela foi escrita em **módulos**: cada arquivo trata de um assunto e pode ser lido sozinho, mas a ordem numérica conta a história do projeto do começo ao fim.

A documentação foi pensada para **qualquer leitor**, inclusive quem nunca montou um circuito. Sempre que um termo técnico aparece pela primeira vez, ele é explicado em linguagem do dia a dia.

> **Fonte da verdade:** o código em `sketch_wifi_light_station/`, os testes em `tests/` e o esquemático em `Esquemático/`. Se algo aqui divergir deles, eles valem, e esta documentação deve ser corrigida.

---

## Por onde começar

A Tabela 1 sugere trilhas de leitura conforme o seu objetivo.

**Tabela 1 — Trilhas de leitura**

| Quem é você | O que quer | Leia, nesta ordem |
| --- | --- | --- |
| Maker / quem vai montar | Montar e usar a estação | [01](01-visao-geral.md) → [02](02-guia-de-montagem.md) → [05](05-build-e-ambiente.md) → [07](07-solucao-de-problemas.md) |
| Estudante de eletrônica | Entender o divisor de tensão e o ADC | [03](03-hardware-e-esquematico.md) → [01](01-visao-geral.md) |
| Desenvolvedor | Alterar o firmware e os testes | [04](04-arquitetura.md) → [05](05-build-e-ambiente.md) → [06](06-testes.md) → [09](09-contribuindo.md) |

---

## Mapa dos módulos

| # | Módulo | Do que trata |
| --- | --- | --- |
| 01 | [Visão geral](01-visao-geral.md) | Objetivo, como funciona em alto nível e fluxo de dados |
| 02 | [Guia de montagem](02-guia-de-montagem.md) | Lista de peças, passo a passo na protoboard, tabela de ligações e checklist |
| 03 | [Hardware e esquemático](03-hardware-e-esquematico.md) | Cada bloco do esquemático, cálculo do divisor, ADC e simulação no LTspice |
| 04 | [Arquitetura do firmware](04-arquitetura.md) | Módulos (`luz.h/.cpp` × `.ino`), laço principal, rotas HTTP, JSON e mDNS |
| 05 | [Build e ambiente](05-build-e-ambiente.md) | Arduino IDE, core, bibliotecas com versão, `secrets.h`, upload e `arduino-cli` |
| 06 | [Testes](06-testes.md) | O que é testado, como rodar, CI e como adicionar testes |
| 07 | [Solução de problemas](07-solucao-de-problemas.md) | Sintoma → causa → solução |
| 09 | [Contribuindo](09-contribuindo.md) | Branch, pull request, template e checklist |

---

## Convenções desta documentação

- **Código e nomes de arquivo** aparecem em `fonte monoespaçada`, por exemplo `luz.cpp`.
- **Links para o código** apontam para o arquivo no repositório, por exemplo [luz.cpp](../sketch_wifi_light_station/luz.cpp).
- **Diagramas** usam [Mermaid](https://mermaid.js.org/), que o GitHub desenha automaticamente.
- **Tabelas** são numeradas dentro de cada módulo e citadas no texto antes de aparecerem.
- Tudo em **português (pt-BR)**, como o código, os comentários e a página web.

## Outros documentos do repositório

| Documento | Para quê |
| --- | --- |
| [README.md](../README.md) | Cartão de boas-vindas do projeto (prints, links e autor) |
| [Esquemático/wifi_light_station.asc](../Esquemático/wifi_light_station.asc) | Esquemático LTspice |
| [post_linkedin.txt](../post_linkedin.txt) | Rascunho de post de divulgação |
| [.github/PULL_REQUEST_TEMPLATE.md](../.github/PULL_REQUEST_TEMPLATE.md) | Modelo de pull request |
| [LICENSE](../LICENSE) | Licença MIT |
