#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include <string.h>
#include <Arduino_GFX_Library.h>

#define BLACK   0x0000
#define WHITE   0xFFFF
#define CYAN    0x07FF
#define YELLOW  0xFFE0
#define GREEN   0x07E0
#define ORANGE  0xFD20

// Wi-Fi e localização ficam em config.h (copie config.example.h para config.h)
#include "config.h"

// ---------- Pinos da tela ----------
#define TFT_SCK   4
#define TFT_MOSI  6
#define TFT_CS    7
#define TFT_DC    3
#define TFT_RST   10

Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, -1, FSPI);
// Tela 2.25" ST7789P3 76x284: o chip tem memória 240x320, a área visível fica no meio
// (offset de coluna (240-76)/2 = 82 e de linha (320-284)/2 = 18).
// Rotação 1 = deitada; se ficar de cabeça para baixo, troque para 3.
// Se aparecer uma faixa de chuvisco na borda, ajuste os offsets 82/18.
const uint8_t ROTACAO = 1;
// Este painel já vem com as cores certas sem inversão; se o fundo ficar branco, troque para true.
const bool INVERTE_CORES = false;
Arduino_GFX *gfx = new Arduino_ST7789(bus, TFT_RST, ROTACAO, INVERTE_CORES, 76, 284, 82, 18, 82, 18);
const int16_t TELA_L = 284;
const int16_t TELA_A = 76;

// ---------- 4 caixas em grade 2x2: rótulo pequeno à esquerda, valor grande à direita ----------
const int16_t MARGEM = 2;
const int16_t CAIXA_L = (TELA_L - 3 * MARGEM) / 2;   // 139 px
const int16_t CAIXA_A = (TELA_A - 3 * MARGEM) / 2;   // 35 px
const uint8_t ROTULO_SIZE = 1;                       // 6x8 px por letra
const uint8_t VALOR_SIZE = 3;                        // 18x24 px por letra
const int16_t PADDING = 6;
const int16_t VALOR_X0 = PADDING + 4 * 6 * ROTULO_SIZE + 2;   // onde começa a área do valor

enum Caixa { CX_TEMP, CX_UMID, CX_SENS, CX_HORA, NUM_CAIXAS };
const char *ROTULOS[NUM_CAIXAS] = { "TEMP", "UMID", "SENS", "HORA" };
const uint16_t CORES[NUM_CAIXAS] = { CYAN, GREEN, YELLOW, ORANGE };
char valorDesenhado[NUM_CAIXAS][12];

// ---------- Clima da internet (Open-Meteo, grátis, sem cadastro) ----------
float temperatura = NAN;
float umidade = NAN;
float sensacao = NAN;
unsigned long ultimoClima = 0;
bool climaJaTentou = false;
unsigned long intervaloClima = 0;           // 10 min se deu certo, 1 min se falhou
const unsigned long CLIMA_OK = 10UL * 60 * 1000;
const unsigned long CLIMA_FALHOU = 60UL * 1000;

// ---------- Relógio ----------
unsigned long ultimoRelogio = 0;
bool dosPontos = true;

// Se o Wi-Fi cair, tenta reconectar a cada 30 segundos
unsigned long ultimaTentativaWiFi = 0;
void verificaWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - ultimaTentativaWiFi < 30000) return;
  ultimaTentativaWiFi = millis();
  Serial.println("Reconectando Wi-Fi...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
}

// Baixa uma página da internet; devolve "" se falhar
String baixa(const String &url) {
  HTTPClient http;
  http.setTimeout(5000);
  http.begin(url);
  int codigo = http.GET();
  String corpo = (codigo == 200) ? http.getString() : "";
  http.end();
  Serial.printf("GET %s -> %d\n", url.c_str(), codigo);
  return corpo;
}

// Acha "chave" no JSON a partir da posição "de" e lê o número logo depois
bool numeroDepois(const String &json, int de, const char *chave, float &saida) {
  if (de < 0) return false;
  int i = json.indexOf(chave, de);
  if (i < 0) return false;
  i += strlen(chave);
  while (i < (int)json.length() && json[i] == ' ') i++;
  if (i >= (int)json.length() || json[i] == 'n') return false;  // "null"
  saida = json.substring(i, i + 16).toFloat();
  return true;
}

bool atualizaClima() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(LATITUDE, 4) +
               "&longitude=" + String(LONGITUDE, 4) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature"
               "&timezone=auto";
  String json = baixa(url);
  if (json.length() == 0) return false;

  // Os nomes aparecem também em "current_units", então busca dentro do bloco "current"
  int atual = json.indexOf("\"current\":{");
  float t, h, s;
  bool ok = numeroDepois(json, atual, "\"temperature_2m\":", t) &&
            numeroDepois(json, atual, "\"relative_humidity_2m\":", h) &&
            numeroDepois(json, atual, "\"apparent_temperature\":", s);
  if (!ok) return false;
  temperatura = t;
  umidade = h;
  sensacao = s;
  Serial.printf("Clima: %.1f C, %.0f %%, sensacao %.1f C\n", t, h, s);
  return true;
}

void verificaClima() {
  if (climaJaTentou && millis() - ultimoClima < intervaloClima) return;
  climaJaTentou = true;
  ultimoClima = millis();
  intervaloClima = atualizaClima() ? CLIMA_OK : CLIMA_FALHOU;
}

int16_t caixaX(Caixa c) { return MARGEM + (c % 2) * (CAIXA_L + MARGEM); }
int16_t caixaY(Caixa c) { return MARGEM + (c / 2) * (CAIXA_A + MARGEM); }

void desenhaMoldura(Caixa c) {
  gfx->drawRoundRect(caixaX(c), caixaY(c), CAIXA_L, CAIXA_A, 6, CORES[c]);
  gfx->drawRoundRect(caixaX(c) + 1, caixaY(c) + 1, CAIXA_L - 2, CAIXA_A - 2, 5, CORES[c]);
  // Rótulo pequeno, centralizado na altura, encostado à esquerda
  gfx->setTextColor(CORES[c]);
  gfx->setTextSize(ROTULO_SIZE);
  gfx->setCursor(caixaX(c) + PADDING, caixaY(c) + (CAIXA_A - 8 * ROTULO_SIZE) / 2);
  gfx->print(ROTULOS[c]);
  valorDesenhado[c][0] = '\0';
}

// Redesenha o valor (alinhado à direita) só se mudou; com o mesmo tamanho, escreve por cima sem apagar (não pisca)
void atualizaValor(Caixa c, const char *novo) {
  if (strcmp(novo, valorDesenhado[c]) == 0) return;
  int16_t y = caixaY(c) + (CAIXA_A - 8 * VALOR_SIZE) / 2;
  if (strlen(novo) != strlen(valorDesenhado[c])) {
    gfx->fillRect(caixaX(c) + VALOR_X0, y, CAIXA_L - VALOR_X0 - 3, 8 * VALOR_SIZE, BLACK);
  }
  int16_t largura = strlen(novo) * 6 * VALOR_SIZE;
  gfx->setTextColor(CORES[c], BLACK);
  gfx->setTextSize(VALOR_SIZE);
  gfx->setCursor(caixaX(c) + CAIXA_L - PADDING - largura, y);
  gfx->print(novo);
  strncpy(valorDesenhado[c], novo, sizeof(valorDesenhado[c]) - 1);
}

void atualizaClimaNaTela() {
  char texto[12];
  if (isnan(temperatura)) snprintf(texto, sizeof(texto), "--");
  else snprintf(texto, sizeof(texto), "%.1fC", temperatura);
  atualizaValor(CX_TEMP, texto);

  if (isnan(umidade)) snprintf(texto, sizeof(texto), "--");
  else snprintf(texto, sizeof(texto), "%.0f%%", umidade);
  atualizaValor(CX_UMID, texto);

  if (isnan(sensacao)) snprintf(texto, sizeof(texto), "--");
  else snprintf(texto, sizeof(texto), "%.1fC", sensacao);
  atualizaValor(CX_SENS, texto);
}

void atualizaRelogio() {
  if (millis() - ultimoRelogio < 1000) return;
  ultimoRelogio = millis();

  struct tm info;
  char texto[12];
  if (!getLocalTime(&info, 0)) {
    snprintf(texto, sizeof(texto), "--:--");   // ainda sem hora da internet
  } else {
    dosPontos = !dosPontos;
    snprintf(texto, sizeof(texto), dosPontos ? "%02d:%02d" : "%02d %02d", info.tm_hour, info.tm_min);
  }
  atualizaValor(CX_HORA, texto);
}

void setup() {
  Serial.begin(115200);

  gfx->begin();
  gfx->fillScreen(BLACK);
  gfx->setTextWrap(false);
  for (int c = 0; c < NUM_CAIXAS; c++) desenhaMoldura((Caixa)c);
  atualizaClimaNaTela();
  atualizaRelogio();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  // A antena da C3 Super Mini falha com potência máxima; 8.5 dBm resolve na maioria das placas
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "Wi-Fi conectado" : "Wi-Fi falhou (tenta de novo sozinho)");

  // Sincroniza a hora com a internet (o ESP32 continua sincronizando em segundo plano)
  configTime(GMT_OFFSET, DST_OFFSET, "pool.ntp.org", "a.st1.ntp.br");
}

void loop() {
  verificaClima();
  atualizaClimaNaTela();
  atualizaRelogio();
  verificaWiFi();
}