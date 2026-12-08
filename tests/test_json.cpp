#include <string.h>

#include "unity.h"
#include "luz.h"

void setUp() {}
void tearDown() {}

static Leitura exemplo() {
  Leitura l;
  l.percentual = 57.34f;
  l.media_mV = 1762.6f;
  l.bruto_mV = 1770;
  l.calibracao = {100, 3000};
  l.uptime_ms = 123456;
  l.rssi_dBm = -61;
  return l;
}

static void test_json_completo() {
  char buf[256];
  Leitura l = exemplo();
  int n = montaJson(buf, sizeof(buf), l);
  const char* esperado =
      "{\"percentual\":57.3,\"nivel\":\"Ambiente\",\"media_mv\":1763,"
      "\"bruto_mv\":1770,\"calibracao\":{\"escuro_mv\":100,\"claro_mv\":3000},"
      "\"uptime_ms\":123456,\"rssi\":-61}";
  TEST_ASSERT_EQUAL_STRING(esperado, buf);
  TEST_ASSERT_EQUAL_INT((int)strlen(esperado), n);
}

static void test_json_extremos() {
  char buf[256];
  Leitura l = exemplo();
  l.percentual = 100.0f;
  l.uptime_ms = 4294967295UL;
  l.rssi_dBm = 0;
  TEST_ASSERT_GREATER_THAN(0, montaJson(buf, sizeof(buf), l));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"percentual\":100.0"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"nivel\":\"Muito claro\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"uptime_ms\":4294967295"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"rssi\":0}"));
}

static void test_buffer_pequeno_retorna_erro_e_string_vazia() {
  char buf[32];
  memset(buf, 'x', sizeof(buf));
  TEST_ASSERT_EQUAL_INT(-1, montaJson(buf, sizeof(buf), exemplo()));
  TEST_ASSERT_EQUAL_STRING("", buf);
}

static void test_buffer_nulo() {
  TEST_ASSERT_EQUAL_INT(-1, montaJson(nullptr, 100, exemplo()));
  char buf[4];
  TEST_ASSERT_EQUAL_INT(-1, montaJson(buf, 0, exemplo()));
}

static void test_json_cabe_no_buffer_do_firmware() {
  // O .ino usa char[192]; o pior caso precisa caber.
  char buf[192];
  Leitura l;
  l.percentual = 100.0f;
  l.media_mV = 65535.0f;
  l.bruto_mV = 65535;
  l.calibracao = {65535, 65535};
  l.uptime_ms = 4294967295UL;
  l.rssi_dBm = -2147483647L;
  TEST_ASSERT_GREATER_THAN(0, montaJson(buf, sizeof(buf), l));
}

static void test_json_balanceado() {
  char buf[256];
  montaJson(buf, sizeof(buf), exemplo());
  int chaves = 0, aspas = 0;
  for (const char* p = buf; *p; p++) {
    if (*p == '{') chaves++;
    if (*p == '}') chaves--;
    if (*p == '"') aspas++;
    TEST_ASSERT_TRUE(chaves >= 0);
  }
  TEST_ASSERT_EQUAL_INT(0, chaves);
  TEST_ASSERT_EQUAL_INT(0, aspas % 2);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_json_completo);
  RUN_TEST(test_json_extremos);
  RUN_TEST(test_buffer_pequeno_retorna_erro_e_string_vazia);
  RUN_TEST(test_buffer_nulo);
  RUN_TEST(test_json_cabe_no_buffer_do_firmware);
  RUN_TEST(test_json_balanceado);
  return UNITY_END();
}
