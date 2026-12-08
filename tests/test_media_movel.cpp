#include "unity.h"
#include "luz.h"

void setUp() {}
void tearDown() {}

static void test_vazia_retorna_zero() {
  MediaMovel m(10);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, m.media());
  TEST_ASSERT_EQUAL_UINT8(0, m.quantidade());
  TEST_ASSERT_FALSE(m.cheio());
}

static void test_parcial_usa_so_amostras_recebidas() {
  MediaMovel m(10);
  m.adiciona(1000);
  m.adiciona(2000);
  TEST_ASSERT_EQUAL_UINT8(2, m.quantidade());
  TEST_ASSERT_EQUAL_FLOAT(1500.0f, m.media());
}

static void test_cheia_descarta_a_mais_antiga() {
  MediaMovel m(3);
  m.adiciona(100);
  m.adiciona(200);
  m.adiciona(300);
  TEST_ASSERT_TRUE(m.cheio());
  TEST_ASSERT_EQUAL_FLOAT(200.0f, m.media());
  m.adiciona(400);  // sai o 100
  TEST_ASSERT_EQUAL_FLOAT(300.0f, m.media());
  m.adiciona(500);  // sai o 200
  m.adiciona(600);  // sai o 300
  TEST_ASSERT_EQUAL_FLOAT(500.0f, m.media());
  TEST_ASSERT_EQUAL_UINT8(3, m.quantidade());
}

static void test_janela_de_dez_suaviza_pico() {
  MediaMovel m(10);
  for (int i = 0; i < 10; i++) m.adiciona(1000);
  m.adiciona(3000);  // pico isolado
  TEST_ASSERT_EQUAL_FLOAT(1200.0f, m.media());
}

static void test_muitas_voltas_sem_deriva() {
  MediaMovel m(10);
  for (int i = 0; i < 100000; i++) m.adiciona((uint16_t)(i % 4096));
  // últimas 10 amostras: i = 99990..99999 -> (i % 4096) = 1686..1695
  TEST_ASSERT_EQUAL_FLOAT(1690.5f, m.media());
}

static void test_valores_maximos_nao_estouram() {
  MediaMovel m(MediaMovel::MAX_AMOSTRAS);
  for (int i = 0; i < 100; i++) m.adiciona(65535);
  TEST_ASSERT_EQUAL_FLOAT(65535.0f, m.media());
}

static void test_janela_limitada() {
  TEST_ASSERT_EQUAL_UINT8(1, MediaMovel(0).janela());
  TEST_ASSERT_EQUAL_UINT8(MediaMovel::MAX_AMOSTRAS, MediaMovel(200).janela());
}

static void test_limpa_reinicia() {
  MediaMovel m(4);
  for (int i = 0; i < 6; i++) m.adiciona(900);
  m.limpa();
  TEST_ASSERT_EQUAL_UINT8(0, m.quantidade());
  m.adiciona(100);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, m.media());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_vazia_retorna_zero);
  RUN_TEST(test_parcial_usa_so_amostras_recebidas);
  RUN_TEST(test_cheia_descarta_a_mais_antiga);
  RUN_TEST(test_janela_de_dez_suaviza_pico);
  RUN_TEST(test_muitas_voltas_sem_deriva);
  RUN_TEST(test_valores_maximos_nao_estouram);
  RUN_TEST(test_janela_limitada);
  RUN_TEST(test_limpa_reinicia);
  return UNITY_END();
}
