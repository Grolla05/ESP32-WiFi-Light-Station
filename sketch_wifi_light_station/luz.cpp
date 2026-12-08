#include "luz.h"

#include <stdio.h>
#include <string.h>

// ----------------------------- MediaMovel ----------------------------------
MediaMovel::MediaMovel(uint8_t janela)
    : janela_(janela == 0 ? 1 : (janela > MAX_AMOSTRAS ? MAX_AMOSTRAS : janela)) {
  limpa();
}

void MediaMovel::limpa() {
  memset(buf_, 0, sizeof(buf_));
  pos_ = 0;
  cheio_ = false;
  soma_ = 0;
}

void MediaMovel::adiciona(uint16_t amostra) {
  if (cheio_) soma_ -= buf_[pos_];
  buf_[pos_] = amostra;
  soma_ += amostra;
  pos_++;
  if (pos_ >= janela_) {
    pos_ = 0;
    cheio_ = true;
  }
}

float MediaMovel::media() const {
  uint8_t n = quantidade();
  if (n == 0) return 0.0f;
  return (float)soma_ / (float)n;
}

// ----------------------------- Calibração ----------------------------------
bool calibracaoValida(const Calibracao& c) {
  int diff = (int)c.claro_mV - (int)c.escuro_mV;
  if (diff < 0) diff = -diff;
  return diff >= CALIBRACAO_FAIXA_MIN_MV;
}

float paraPercentual(float mV, const Calibracao& cal) {
  const Calibracao& c = calibracaoValida(cal) ? cal : CALIBRACAO_PADRAO;
  float pct = (mV - (float)c.escuro_mV) * 100.0f / ((float)c.claro_mV - (float)c.escuro_mV);
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

PontoCalibracao interpretaPonto(const char* texto) {
  if (texto == nullptr) return PontoCalibracao::Invalido;
  if (strcmp(texto, "escuro") == 0) return PontoCalibracao::Escuro;
  if (strcmp(texto, "claro") == 0) return PontoCalibracao::Claro;
  if (strcmp(texto, "reset") == 0) return PontoCalibracao::Reset;
  return PontoCalibracao::Invalido;
}

bool aplicaCalibracao(Calibracao& c, PontoCalibracao ponto, uint16_t leitura) {
  Calibracao nova = c;
  switch (ponto) {
    case PontoCalibracao::Escuro: nova.escuro_mV = leitura; break;
    case PontoCalibracao::Claro:  nova.claro_mV = leitura; break;
    case PontoCalibracao::Reset:  c = CALIBRACAO_PADRAO; return true;
    default: return false;
  }
  if (!calibracaoValida(nova)) return false;
  c = nova;
  return true;
}

// ----------------------------- Nível / barra -------------------------------
Nivel classifica(float p) {
  if (p < 10.0f) return Nivel::Escuro;
  if (p < 30.0f) return Nivel::Penumbra;
  if (p < 60.0f) return Nivel::Ambiente;
  if (p < 85.0f) return Nivel::Claro;
  return Nivel::MuitoClaro;
}

const char* nomeNivel(Nivel n) {
  switch (n) {
    case Nivel::Escuro:     return "Escuro";
    case Nivel::Penumbra:   return "Penumbra";
    case Nivel::Ambiente:   return "Ambiente";
    case Nivel::Claro:      return "Claro";
    case Nivel::MuitoClaro: return "Muito claro";
  }
  return "?";
}

uint16_t larguraBarra(float p, uint16_t larguraMax) {
  if (p <= 0.0f) return 0;
  if (p >= 100.0f) return larguraMax;
  return (uint16_t)(p * (float)larguraMax / 100.0f + 0.5f);
}

// ----------------------------- JSON ----------------------------------------
int montaJson(char* buf, size_t tamanho, const Leitura& l) {
  if (buf == nullptr || tamanho == 0) return -1;
  int n = snprintf(buf, tamanho,
                   "{\"percentual\":%.1f,\"nivel\":\"%s\",\"media_mv\":%.0f,"
                   "\"bruto_mv\":%u,\"calibracao\":{\"escuro_mv\":%u,\"claro_mv\":%u},"
                   "\"uptime_ms\":%lu,\"rssi\":%ld}",
                   (double)l.percentual, nomeNivel(classifica(l.percentual)),
                   (double)l.media_mV, (unsigned)l.bruto_mV,
                   (unsigned)l.calibracao.escuro_mV, (unsigned)l.calibracao.claro_mV,
                   (unsigned long)l.uptime_ms, (long)l.rssi_dBm);
  if (n < 0 || (size_t)n >= tamanho) {
    buf[0] = '\0';
    return -1;
  }
  return n;
}
