#pragma once
// Lógica da Estação de Luminosidade em C++ puro (sem Arduino.h): testável no host.
// O .ino só lê o ADC, chama estas funções e desenha/serve o resultado.
#include <stddef.h>
#include <stdint.h>

// ---------------------------------------------------------------------------
// Média móvel de N amostras (buffer circular). Enquanto o buffer não encheu,
// a média usa só as amostras recebidas, para não "puxar para zero" no boot.
// ---------------------------------------------------------------------------
class MediaMovel {
 public:
  static const uint8_t MAX_AMOSTRAS = 32;

  // janela é limitada a [1, MAX_AMOSTRAS].
  explicit MediaMovel(uint8_t janela = 10);

  void     adiciona(uint16_t amostra);
  float    media() const;          // 0 se ainda não recebeu nada
  uint8_t  quantidade() const { return cheio_ ? janela_ : pos_; }
  uint8_t  janela() const { return janela_; }
  bool     cheio() const { return cheio_; }
  void     limpa();

 private:
  uint16_t buf_[MAX_AMOSTRAS];
  uint8_t  janela_;
  uint8_t  pos_;
  bool     cheio_;
  uint32_t soma_;
};

// ---------------------------------------------------------------------------
// Calibração de 2 pontos: tensão (mV) no escuro = 0 %, tensão no claro = 100 %.
// Divisor 3V3 -> LDR -> GPIO34 -> 10k -> GND: mais luz = menos ohms no LDR =
// mais tensão no pino. Funciona também invertido (escuro_mV > claro_mV).
// ---------------------------------------------------------------------------
struct Calibracao {
  uint16_t escuro_mV;
  uint16_t claro_mV;
};

// Padrão de fábrica (LDR GL5528 + 10k em ambiente interno típico).
const Calibracao CALIBRACAO_PADRAO = {100, 3000};
// Distância mínima entre os dois pontos para a reta ter sentido.
const uint16_t CALIBRACAO_FAIXA_MIN_MV = 100;

bool calibracaoValida(const Calibracao& c);

// Converte mV para 0–100 % pela reta dos dois pontos, saturando nas pontas.
// Calibração inválida cai para CALIBRACAO_PADRAO.
float paraPercentual(float mV, const Calibracao& c);

enum class PontoCalibracao { Invalido, Escuro, Claro, Reset };

// Interpreta o parâmetro "ponto" da rota /api/calibrar ("escuro", "claro", "reset").
PontoCalibracao interpretaPonto(const char* texto);

// Aplica um ponto novo usando a leitura atual. Retorna false (e não altera c)
// se a calibração resultante ficaria inválida. Reset volta ao padrão.
bool aplicaCalibracao(Calibracao& c, PontoCalibracao ponto, uint16_t leituraAtual_mV);

// ---------------------------------------------------------------------------
// Faixas qualitativas e barra da OLED
// ---------------------------------------------------------------------------
enum class Nivel { Escuro, Penumbra, Ambiente, Claro, MuitoClaro };

Nivel       classifica(float percentual);    // <10, <30, <60, <85, >=85
const char* nomeNivel(Nivel n);              // texto ASCII (OLED não tem acento)

// Largura em pixels de uma barra de 0–100 % (arredondada, saturada).
uint16_t larguraBarra(float percentual, uint16_t larguraMax);

// ---------------------------------------------------------------------------
// JSON da rota /api/lux
// ---------------------------------------------------------------------------
struct Leitura {
  float      percentual;   // 0–100
  float      media_mV;     // média móvel
  uint16_t   bruto_mV;     // última amostra
  Calibracao calibracao;
  uint32_t   uptime_ms;
  int32_t    rssi_dBm;     // 0 se desconectado
};

// Escreve o JSON em buf (terminado em '\0'). Retorna o tamanho escrito, ou -1
// se buf for nulo/pequeno demais (nesse caso buf fica com string vazia).
int montaJson(char* buf, size_t tamanho, const Leitura& l);
