// Copie este arquivo para config.h (na mesma pasta) e preencha com os seus dados.
// O config.h fica fora do git (.gitignore), então a sua senha não vai para o GitHub.
#pragma once

// ---------- Wi-Fi (rede 2.4 GHz) ----------
const char *WIFI_SSID  = "NOME_DA_REDE";
const char *WIFI_SENHA = "SUA_SENHA_AQUI";

// ---------- Local da previsão do tempo ----------
// Latitude e longitude (Google Maps > clique com o botão direito no mapa)
const float LATITUDE  = -23.5505;   // exemplo: São Paulo
const float LONGITUDE = -46.6333;

// ---------- Fuso horário ----------
const long GMT_OFFSET = -3 * 3600;  // Brasília, UTC-3
const int  DST_OFFSET = 0;          // sem horário de verão
