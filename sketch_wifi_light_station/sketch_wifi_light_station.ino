/*
 * Estação de Luminosidade Wi-Fi — ESP32 + LDR + OLED SSD1306
 * Autor: Felipe Grolla
 *
 *   3V3 -> LDR -> GPIO34 -> 10k -> GND   (divisor; mais luz = mais tensão)
 *   GPIO21 -> SDA da OLED                GPIO22 -> SCL da OLED
 *   3V3    -> VCC da OLED                GND    -> GND comum
 *
 * GPIO34 é ADC1: continua funcionando com o Wi-Fi ligado (ADC2 não).
 * Página web em http://luz.local (ou pelo IP mostrado na OLED); a página
 * busca /api/lux (JSON) a cada 1 s. Calibração de 2 pontos pela página,
 * salva na flash (Preferences).
 *
 * Lógica testável (média móvel, %, calibração, JSON) fica em luz.h/.cpp,
 * sem Arduino.h — ver tests/. Este .ino só cuida de hardware, rede e desenho.
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "luz.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA = 21;
const uint8_t PIN_SCL = 22;
const uint8_t PIN_LDR = 34;  // ADC1_CH6, só entrada

const char* MDNS_NOME = "luz";  // http://luz.local

#define WIFI_RETRY_MS  10000UL
#define AMOSTRA_MS       100UL  // 10 amostras de média = janela de 1 s
#define FRAME_MS         250UL
#define JANELA_MEDIA      10

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
WebServer server(80);
Preferences prefs;

MediaMovel media(JANELA_MEDIA);
Calibracao calibracao = CALIBRACAO_PADRAO;
uint16_t   ultimoBruto_mV = 0;

bool     oledOk              = false;
bool     redeAtiva           = false;  // servidor/mDNS já configurados nesta conexão
bool     servidorIniciado    = false;
uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimaAmostra       = 0;
uint32_t ultimoFrame         = 0;

// ---------------------------------------------------------------------------
// Página embutida (servida da flash). Sem bibliotecas externas: funciona
// sem internet na rede local.
// ---------------------------------------------------------------------------
const char PAGINA[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Estação de Luminosidade</title>
<style>
:root{--bg:#0f1115;--card:#181b22;--txt:#e8e8e8;--sub:#9aa0aa;--luz:#ffcc33}
*{box-sizing:border-box}body{margin:0;font-family:system-ui,sans-serif;background:var(--bg);color:var(--txt);
display:flex;justify-content:center;padding:24px}
.card{background:var(--card);border-radius:16px;padding:24px;width:100%;max-width:420px}
h1{font-size:1.1rem;margin:0 0 16px;color:var(--sub);font-weight:500}
.valor{font-size:4rem;font-weight:700;line-height:1}.valor small{font-size:1.5rem;color:var(--sub)}
.nivel{margin:6px 0 18px;color:var(--luz);font-weight:600}
.barra{height:14px;background:#2a2e38;border-radius:7px;overflow:hidden}
.barra div{height:100%;width:0;background:linear-gradient(90deg,#665200,var(--luz));transition:width .4s}
dl{display:grid;grid-template-columns:1fr auto;gap:6px 12px;margin:18px 0;font-size:.9rem}
dt{color:var(--sub)}dd{margin:0;text-align:right;font-variant-numeric:tabular-nums}
.btns{display:flex;gap:8px;flex-wrap:wrap}button{flex:1;padding:10px;border:0;border-radius:10px;
background:#2a2e38;color:var(--txt);cursor:pointer}button:hover{background:#353a46}
#msg{min-height:1.2em;font-size:.85rem;color:var(--sub);margin-top:10px}
.off{opacity:.45}
</style></head><body>
<div class="card" id="card">
<h1>Estação de Luminosidade Wi-Fi</h1>
<div class="valor"><span id="pct">--</span><small> %</small></div>
<div class="nivel" id="nivel">aguardando...</div>
<div class="barra"><div id="barra"></div></div>
<dl>
<dt>Média (mV)</dt><dd id="media">--</dd>
<dt>Última amostra (mV)</dt><dd id="bruto">--</dd>
<dt>Calibração escuro / claro</dt><dd id="cal">--</dd>
<dt>Sinal Wi-Fi</dt><dd id="rssi">--</dd>
<dt>Ligado há</dt><dd id="up">--</dd>
</dl>
<div class="btns">
<button onclick="cal('escuro')">Marcar escuro (0 %)</button>
<button onclick="cal('claro')">Marcar claro (100 %)</button>
<button onclick="cal('reset')">Padrão</button>
</div>
<div id="msg"></div>
</div>
<script>
const $=id=>document.getElementById(id);
function tempo(ms){let s=Math.floor(ms/1000),h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h+'h '+m+'m '+(s%60)+'s'}
async function atualiza(){
 try{
  const r=await fetch('/api/lux',{cache:'no-store'});const d=await r.json();
  $('pct').textContent=d.percentual.toFixed(1);$('nivel').textContent=d.nivel;
  $('barra').style.width=d.percentual+'%';$('media').textContent=d.media_mv;
  $('bruto').textContent=d.bruto_mv;$('cal').textContent=d.calibracao.escuro_mv+' / '+d.calibracao.claro_mv;
  $('rssi').textContent=d.rssi+' dBm';$('up').textContent=tempo(d.uptime_ms);
  $('card').classList.remove('off');
 }catch(e){$('card').classList.add('off');$('nivel').textContent='sem conexão com a estação'}
}
async function cal(p){
 const r=await fetch('/api/calibrar?ponto='+p,{method:'POST'});
 $('msg').textContent=r.ok?'Calibração salva.':'Não salvei: os pontos escuro e claro precisam ter pelo menos 100 mV de diferença.';
 atualiza();
}
atualiza();setInterval(atualiza,1000);
</script></body></html>)rawliteral";

// ---------------------------------------------------------------------------
// Persistência da calibração
// ---------------------------------------------------------------------------
void carregarCalibracao() {
  prefs.begin("luz", true);
  Calibracao c;
  c.escuro_mV = prefs.getUShort("escuro", CALIBRACAO_PADRAO.escuro_mV);
  c.claro_mV  = prefs.getUShort("claro", CALIBRACAO_PADRAO.claro_mV);
  prefs.end();
  calibracao = calibracaoValida(c) ? c : CALIBRACAO_PADRAO;
}

void salvarCalibracao() {
  prefs.begin("luz", false);
  prefs.putUShort("escuro", calibracao.escuro_mV);
  prefs.putUShort("claro", calibracao.claro_mV);
  prefs.end();
}

// ---------------------------------------------------------------------------
// Leitura
// ---------------------------------------------------------------------------
float percentualAtual() { return paraPercentual(media.media(), calibracao); }

Leitura leituraAtual() {
  Leitura l;
  l.percentual = percentualAtual();
  l.media_mV   = media.media();
  l.bruto_mV   = ultimoBruto_mV;
  l.calibracao = calibracao;
  l.uptime_ms  = millis();
  l.rssi_dBm   = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
  return l;
}

void amostrar() {
  // analogReadMilliVolts usa a calibração de fábrica (eFuse) do ADC.
  ultimoBruto_mV = (uint16_t)analogReadMilliVolts(PIN_LDR);
  media.adiciona(ultimoBruto_mV);
}

// ---------------------------------------------------------------------------
// Rotas HTTP
// ---------------------------------------------------------------------------
void rotaPagina() { server.send_P(200, "text/html; charset=utf-8", PAGINA); }

void rotaLux() {
  char json[192];
  if (montaJson(json, sizeof(json), leituraAtual()) < 0) {
    server.send(500, "application/json", "{\"erro\":\"json\"}");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void rotaCalibrar() {
  PontoCalibracao ponto = interpretaPonto(server.arg("ponto").c_str());
  uint16_t atual = (uint16_t)(media.media() + 0.5f);
  if (!aplicaCalibracao(calibracao, ponto, atual)) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  salvarCalibracao();
  server.send(200, "application/json", "{\"ok\":true}");
}

void rotaNaoEncontrada() { server.send(404, "text/plain", "Nao encontrado"); }

// ---------------------------------------------------------------------------
// Wi-Fi não bloqueante + mDNS refeito a cada reconexão
// ---------------------------------------------------------------------------
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!redeAtiva) {
      redeAtiva = true;
      if (!servidorIniciado) {
        server.begin();
        servidorIniciado = true;
      }
      MDNS.end();
      if (MDNS.begin(MDNS_NOME)) MDNS.addService("http", "tcp", 80);
      Serial.printf("Conectado: http://%s  (http://%s.local)\n",
                    WiFi.localIP().toString().c_str(), MDNS_NOME);
    }
    return;
  }
  redeAtiva = false;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

// ---------------------------------------------------------------------------
// OLED: valor grande, nível, barra e endereço
// ---------------------------------------------------------------------------
void desenhar() {
  if (!oledOk) return;
  float pct = percentualAtual();

  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("Luminosidade"));
  display.setCursor(80, 0);
  display.print(nomeNivel(classifica(pct)));

  display.setTextSize(3);
  display.setCursor(0, 14);
  display.printf("%3d%%", (int)(pct + 0.5f));

  const int16_t yBarra = 40, alturaBarra = 9, larguraMax = OLED_LARGURA - 4;
  display.drawRect(0, yBarra, OLED_LARGURA, alturaBarra, WHITE);
  display.fillRect(2, yBarra + 2, larguraBarra(pct, larguraMax), alturaBarra - 4, WHITE);

  display.setTextSize(1);
  display.setCursor(0, 54);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print(F("conectando Wi-Fi..."));
  }
  display.display();
}

void setup() {
  Serial.begin(115200);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LDR, ADC_11db);  // faixa ~0–3,1 V
  carregarCalibracao();

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO);
  if (!oledOk) {
    // Sem OLED a estação continua servindo a página.
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
  } else {
    display.clearDisplay();
    display.display();
  }

  server.on("/", HTTP_GET, rotaPagina);
  server.on("/api/lux", HTTP_GET, rotaLux);
  server.on("/api/calibrar", HTTP_POST, rotaCalibrar);
  server.onNotFound(rotaNaoEncontrada);

  WiFi.setHostname(MDNS_NOME);  // antes de mode/begin
  WiFi.mode(WIFI_STA);
}

void loop() {
  garantirWiFi();
  if (servidorIniciado) server.handleClient();  // chamado a cada volta: página nunca trava

  uint32_t agora = millis();
  if (agora - ultimaAmostra >= AMOSTRA_MS) {
    ultimaAmostra = agora;
    amostrar();
  }
  if (agora - ultimoFrame >= FRAME_MS) {
    ultimoFrame = agora;
    desenhar();
  }
}
