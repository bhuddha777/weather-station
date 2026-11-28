# Weather Station

Mini estação meteorológica com **ESP32-C3 Super Mini** e tela **TFT 2.25" ST7789P3 (76x284)**, feita para ficar embutida num filtro de linha e alimentada pela saída USB 5 V dele.

Mostra em 4 caixas coloridas (grade 2x2):

| Caixa | Dado | Fonte |
|---|---|---|
| TEMP | Temperatura (°C) | [Open-Meteo](https://open-meteo.com) |
| UMID | Umidade relativa (%) | Open-Meteo |
| SENS | Sensação térmica (°C) | Open-Meteo |
| HORA | Hora (HH:MM, dois-pontos piscando) | NTP |

Não precisa de sensor nem de chave de API: o clima vem da internet (Open-Meteo é grátis e sem cadastro) e é atualizado a cada 10 minutos (1 minuto se falhar). O Wi-Fi reconecta sozinho se cair.

## Material

- ESP32-C3 Super Mini
- Módulo TFT 2.25" ST7789P3 76x284 (8 pinos: GND, VCC, SCL, SDA, RST, DC, CS, BL)
- Fonte 5 V (carregador USB ou saída USB de um filtro de linha)

## Ligações

| Tela | ESP32-C3 |
|---|---|
| GND | G |
| VCC | 3V3 |
| SCL | GPIO 4 |
| SDA | GPIO 6 |
| RST | GPIO 10 |
| DC | GPIO 3 |
| CS | GPIO 7 |
| BL | **G (GND)** |

Alimentação: 5 V da fonte no pino **5V** da ESP e GND no **G**.

### Observações importantes

- **Luz de fundo invertida:** neste módulo o BL acende em nível **baixo**. Com o BL no 3,3 V a imagem fica quase invisível; ligue o BL no GND.
- **VCC da tela em 3,3 V:** o módulo tem regulador próprio e aceita 5 V, mas aí o regulador esquenta à toa. No 3,3 V o brilho é o mesmo.
- **Não alimente pelos pinos e pelo USB ao mesmo tempo:** a maioria das C3 Super Mini não tem diodo separando os dois. Para gravar, desligue a fonte externa.
- **Wi-Fi da C3 Super Mini:** a antena dessas placas costuma falhar em potência máxima; o código usa `WiFi.setTxPower(WIFI_POWER_8_5dBm)`.
- Evite GPIO 2, 8 e 9 (strapping) e 20/21 (UART) para outras ligações.
- Se montar dentro de um filtro de linha: solde com ele fora da tomada, pegue 5 V e GND só do lado da saída USB e isole a placa dos contatos de 127/220 V.

## Configuração

1. Instale na Arduino IDE:
   - Placas: **esp32** (Espressif), versão 3.x
   - Biblioteca: **GFX Library for Arduino** (moononournation)
2. Copie `WeatherStation/config.example.h` para `WeatherStation/config.h` e preencha:
   - nome e senha da rede Wi-Fi (2.4 GHz)
   - latitude e longitude do local
   - fuso horário (padrão: UTC-3)
3. Placa: **ESP32C3 Dev Module**, com **USB CDC On Boot: Enabled** (para ver o monitor serial pela USB).
4. Grave e abra o monitor serial em 115200 para acompanhar a conexão e as leituras.

`config.h` está no `.gitignore`, então a sua senha não vai para o repositório.

## Ajustes da tela

No começo do `WeatherStation.ino`:

- `ROTACAO = 1`: troque para `3` se a imagem ficar de cabeça para baixo.
- `INVERTE_CORES = false`: troque para `true` se o fundo ficar branco.
- Offsets `82, 18`: a memória do ST7789 é 240x320 e a área visível 76x284 fica no meio. Ajuste se aparecer chuvisco em alguma borda.

## Uso de memória

Cerca de 1,18 MB (90%) da partição padrão de 1,3 MB.
