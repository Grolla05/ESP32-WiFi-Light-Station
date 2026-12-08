#include "unity.h"
#include "luz.h"

void setUp() {}
void tearDown() {}

static void test_pontos_da_calibracao_viram_0_e_100() {
  Calibracao c = {200, 2200};
  TEST_ASSERT_EQUAL_FLOAT(0.0f, paraPercentual(200, c));
  TEST_ASSERT_EQUAL_FLOAT(100.0f, paraPercentual(2200, c));
  TEST_ASSERT_EQUAL_FLOAT(50.0f, paraPercentual(1200, c));
  TEST_ASSERT_EQUAL_FLOAT(25.0f, paraPercentual(700, c));
}

static void test_satura_fora_da_faixa() {
  Calibracao c = {200, 2200};
  TEST_ASSERT_EQUAL_FLOAT(0.0f, paraPercentual(0, c));
  TEST_ASSERT_EQUAL_FLOAT(100.0f, paraPercentual(3300, c));
}

static void test_calibracao_invertida() {
  // LDR no lado de baixo do divisor: mais luz = menos tensão.
  Calibracao c = {3000, 1000};
  TEST_ASSERT_EQUAL_FLOAT(0.0f, paraPercentual(3000, c));
  TEST_ASSERT_EQUAL_FLOAT(100.0f, paraPercentual(1000, c));
  TEST_ASSERT_EQUAL_FLOAT(75.0f, paraPercentual(1500, c));
}

static void test_calibracao_invalida_usa_padrao() {
  Calibracao ruim = {1500, 1550};
  TEST_ASSERT_FALSE(calibracaoValida(ruim));
  TEST_ASSERT_EQUAL_FLOAT(paraPercentual(1550, CALIBRACAO_PADRAO), paraPercentual(1550, ruim));
  TEST_ASSERT_TRUE(calibracaoValida(CALIBRACAO_PADRAO));
}

static void test_faixa_minima_exata_e_valida() {
  Calibracao c = {1000, (uint16_t)(1000 + CALIBRACAO_FAIXA_MIN_MV)};
  TEST_ASSERT_TRUE(calibracaoValida(c));
  c.claro_mV = (uint16_t)(1000 + CALIBRACAO_FAIXA_MIN_MV - 1);
  TEST_ASSERT_FALSE(calibracaoValida(c));
}

static void test_interpreta_ponto() {
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Escuro, (int)interpretaPonto("escuro"));
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Claro, (int)interpretaPonto("claro"));
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Reset, (int)interpretaPonto("reset"));
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Invalido, (int)interpretaPonto("CLARO"));
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Invalido, (int)interpretaPonto(""));
  TEST_ASSERT_EQUAL_INT((int)PontoCalibracao::Invalido, (int)interpretaPonto(nullptr));
}

static void test_aplica_escuro_e_claro() {
  Calibracao c = CALIBRACAO_PADRAO;
  TEST_ASSERT_TRUE(aplicaCalibracao(c, PontoCalibracao::Escuro, 350));
  TEST_ASSERT_TRUE(aplicaCalibracao(c, PontoCalibracao::Claro, 2600));
  TEST_ASSERT_EQUAL_UINT16(350, c.escuro_mV);
  TEST_ASSERT_EQUAL_UINT16(2600, c.claro_mV);
}

static void test_rejeita_ponto_perto_demais_sem_alterar() {
  Calibracao c = {350, 2600};
  TEST_ASSERT_FALSE(aplicaCalibracao(c, PontoCalibracao::Claro, 400));
  TEST_ASSERT_EQUAL_UINT16(350, c.escuro_mV);
  TEST_ASSERT_EQUAL_UINT16(2600, c.claro_mV);
  TEST_ASSERT_FALSE(aplicaCalibracao(c, PontoCalibracao::Invalido, 1000));
  TEST_ASSERT_EQUAL_UINT16(2600, c.claro_mV);
}

static void test_reset_volta_ao_padrao() {
  Calibracao c = {350, 2600};
  TEST_ASSERT_TRUE(aplicaCalibracao(c, PontoCalibracao::Reset, 0));
  TEST_ASSERT_EQUAL_UINT16(CALIBRACAO_PADRAO.escuro_mV, c.escuro_mV);
  TEST_ASSERT_EQUAL_UINT16(CALIBRACAO_PADRAO.claro_mV, c.claro_mV);
}

static void test_classifica_faixas() {
  TEST_ASSERT_EQUAL_STRING("Escuro", nomeNivel(classifica(0)));
  TEST_ASSERT_EQUAL_STRING("Escuro", nomeNivel(classifica(9.9f)));
  TEST_ASSERT_EQUAL_STRING("Penumbra", nomeNivel(classifica(10)));
  TEST_ASSERT_EQUAL_STRING("Ambiente", nomeNivel(classifica(30)));
  TEST_ASSERT_EQUAL_STRING("Claro", nomeNivel(classifica(60)));
  TEST_ASSERT_EQUAL_STRING("Muito claro", nomeNivel(classifica(85)));
  TEST_ASSERT_EQUAL_STRING("Muito claro", nomeNivel(classifica(100)));
}

static void test_largura_barra() {
  TEST_ASSERT_EQUAL_UINT16(0, larguraBarra(0, 124));
  TEST_ASSERT_EQUAL_UINT16(0, larguraBarra(-5, 124));
  TEST_ASSERT_EQUAL_UINT16(62, larguraBarra(50, 124));
  TEST_ASSERT_EQUAL_UINT16(124, larguraBarra(100, 124));
  TEST_ASSERT_EQUAL_UINT16(124, larguraBarra(140, 124));
  TEST_ASSERT_EQUAL_UINT16(1, larguraBarra(0.5f, 124));  // 0,62 px arredonda para 1
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_pontos_da_calibracao_viram_0_e_100);
  RUN_TEST(test_satura_fora_da_faixa);
  RUN_TEST(test_calibracao_invertida);
  RUN_TEST(test_calibracao_invalida_usa_padrao);
  RUN_TEST(test_faixa_minima_exata_e_valida);
  RUN_TEST(test_interpreta_ponto);
  RUN_TEST(test_aplica_escuro_e_claro);
  RUN_TEST(test_rejeita_ponto_perto_demais_sem_alterar);
  RUN_TEST(test_reset_volta_ao_padrao);
  RUN_TEST(test_classifica_faixas);
  RUN_TEST(test_largura_barra);
  return UNITY_END();
}
