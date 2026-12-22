# Central Broker IoT — Guition JC4827W543 (ESP32-S3)

Central IoT autônoma baseada na placa **Guition JC4827W543N** (**ESP32-S3** + display **4.3" 480×272 NV3041A QSPI**, sem touch), combinando **Broker MQTT embarcado (`PicoMQTT`)**, **display físico configurável**, **dashboard web SPA responsivo** e **histórico persistente em cartão MicroSD**.

Projetada inicialmente para receber a telemetria da [`Controladora-de-umidade`](../Controladora-de-umidade) (ESP8266 + AHT10), mas construída para aceitar **qualquer novo sensor MQTT no futuro sem recompilar nem regravar a central**.

---

## Principais Recursos

- **Broker MQTT Embarcado (`:1883`):** dispensa Raspberry Pi, PC ligado ou serviços na nuvem; seus sensores ESP8266/ESP32 publicam diretamente na tela.
- **Autodescoberta em Tempo Real:** cataloga automaticamente novos tópicos MQTT (até 48 tópicos) e campos JSON aninhados (ex.: `temperature_c`, `battery.voltage_v`), prontos para virar cards na tela sem alterar firmware.
- **Display 4.3" 480×272 Personalizável:** grade configurável (`1..3` colunas × `1..2` linhas), múltiplas páginas com rotação automática, cores por card, alertas visuais de mínimo/máximo, indicação de leitura antiga (> 15 min) e brilho PWM ajustável (5%–100%).
- **Dashboard Web Responsivo (`http://central.local`):** visualização ao vivo, editor visual de layout/widgets, inspetor de tópicos MQTT, gráficos históricos, exportação CSV e controle de brilho/página (ideal para a variante sem touch).
- **Histórico Persistente no MicroSD:** gravação diária em `/history/YYYY-MM-DD.jsonl` e configuração em `/config/layout.json`, com fallback automático para LittleFS interno se não houver cartão inserido.
- **Resiliência de Rede:** suporte a IP estático, mDNS (`central.local`), sincronização NTP (UTC-3 Brasília), reconexão automática de Wi-Fi e Access Point de emergência (`Central-Broker-Setup`).
- **Segurança & Restauração no Boot:** página de login protegida por cookie de sessão (`HttpOnly`, padrão `admin` / `dogmeat`), restauração automática das últimas leituras no boot (`/config/last_state.json` + histórico SD) e correção de contraste/gamma com LUT de 256 bytes (custo zero por frame).

---

## Stack Tecnológica

| Camada | Tecnologia / Biblioteca | Papel no Projeto |
| :--- | :--- | :--- |
| **Hardware** | **Guition JC4827W543N** (ESP32-S3, 240 MHz Dual-Core, 8 MB OPI PSRAM) | Controlador principal, Wi-Fi 2.4 GHz, display QSPI 4.3" (`480×272` NV3041A) e slot MicroSD (SPI) |
| **Linguagem & SDK** | **C++17** / **Arduino SDK** (`esp32:esp32` Core 4.0+) | Firmware modularizado em Clean Code |
| **Broker MQTT** | **PicoMQTT** (`1.3+`, `PicoMQTT::Server`) | Broker MQTT 3.1.1 embarcado na porta TCP `1883` com captura wildcard (`#`) |
| **Gráficos & Display** | **GFX Library for Arduino** (`Arduino_GFX` 1.7+, `Arduino_ESP32QSPI`, `Arduino_NV3041A`, `Arduino_Canvas`) | Renderização sem *flicker* em PSRAM, PWM backlight (`ledcAttach`) e LUT Gamma 256B |
| **Servidor Web & Rede** | `WebServer`, `WiFi`, `ESPmDNS`, `NTP (SNTP)` | API REST JSON/CSV, servidor HTTP `:80`, mDNS (`central.local`) e relógio UTC-3 |
| **Frontend Web** | **HTML5 + CSS3 + JavaScript (Vanilla ES6 + Canvas 2D)** em `PROGMEM` | SPA dark-mode 100% offline (sem CDN), editor visual de tela e gráficos de histórico |
| **Serialização** | **ArduinoJson** (`v7`) | Parse de telemetria, autodescoberta de campos JSON e persistência de layout/estado |
| **Armazenamento** | **MicroSD FAT32** (`SD` SPI) + **LittleFS** (fallback) | Histórico diário em JSON Lines (`/history/YYYY-MM-DD.jsonl`), `/config/layout.json` e `/config/last_state.json` |
| **Build & Automação** | **Arduino CLI**, **Bash (WSL2/Linux)**, **PowerShell**, **usbipd-win**, **Git** | Compilação, gravação (`esptool`), monitor serial e versionamento |

---

## Estrutura do Projeto

```text
Central-Broker-JC4827W543/
├── firmware/
│   └── central_hub/
│       ├── central_hub.ino          # Sketch principal (Arduino-ESP32)
│       ├── config.h                 # Pinos NV3041A QSPI, MicroSD SPI e limites
│       ├── secrets.h.example        # Modelo de credenciais Wi-Fi / IP / MQTT
│       └── src/                     # Modelos, broker, registry, storage, display e web
├── docs/
│   ├── HARDWARE.md                  # Especificacoes, pinout, MicroSD FAT32 e dicas de flash
│   ├── ARCHITECTURE.md              # Diagrama Mermaid, fluxo de dados e modularidade runtime
│   └── API_AND_MQTT.md              # API REST, schema layout.json e integracao com o ESP8266
├── scripts/
│   ├── build.sh                     # Automacao para WSL2 / Linux (arduino-cli)
│   ├── build.ps1                    # Automacao nativa para Windows PowerShell
│   └── wsl-usb.ps1                  # Passthrough USB do ESP32-S3 para WSL2 (usbipd-win)
├── .gitattributes
├── .gitignore
└── README.md
```

---

## Início Rápido (WSL2 + Windows)

### 1. Instalar dependências e SDK do ESP32-S3 (primeira vez)

No terminal **WSL2 (Ubuntu/Linux)**, na pasta do projeto:

```bash
chmod +x scripts/build.sh
./scripts/build.sh setup
```

> O script adiciona `~/.local/bin` ao `PATH`, instala o core `esp32:esp32` e as bibliotecas `GFX Library for Arduino`, `PicoMQTT` e `ArduinoJson`.

### 2. Configurar credenciais (`secrets.h`)

```bash
cp firmware/central_hub/secrets.h.example firmware/central_hub/secrets.h
```

Edite `firmware/central_hub/secrets.h` informando `WIFI_SSID`, `WIFI_PASSWORD` e, opcionalmente, ative `USE_STATIC_IP = true` (recomendado para que sensores ESP8266 encontrem o broker sempre no mesmo IP).

> O arquivo `firmware/central_hub/secrets.h` é ignorado pelo Git (`.gitignore`).

### 3. Compilar o firmware

```bash
./scripts/build.sh compile
```

*(Variantes JC4827W543 com 16 MB de Flash também podem passar `-f "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=huge_app,CDCOnBoot=cdc"`.)*

### 4. Anexar o JC4827W543 ao WSL2

Conecte a placa via cabo **USB-C de dados** em uma porta com boa alimentação (`5V ≥ 1A`) e execute no **PowerShell do Windows**:

```powershell
.\scripts\wsl-usb.ps1 -Action attach
```

O helper detecta automaticamente o USB nativo do ESP32-S3 (`303a:1001` / *USB JTAG/serial debug unit*) ou conversores CH340/CP210x e expõe a porta (geralmente `/dev/ttyACM0`) no WSL2.

### 5. Gravar e acompanhar os logs

No terminal **WSL2**:

```bash
./scripts/build.sh all
./scripts/build.sh monitor
```

> **Windows PowerShell nativo (alternativa sem WSL2):**
> ```powershell
> .\scripts\build.ps1 -Action setup
> Copy-Item firmware\central_hub\secrets.h.example firmware\central_hub\secrets.h
> .\scripts\build.ps1 -Action all -Port COM4
> .\scripts\build.ps1 -Action monitor -Port COM4
> ```

---

## Como Acessar o Dashboard Web

1. Aguarde a placa conectar-se ao Wi-Fi (o endereço IP aparecerá no topo do display 4.3" e no Monitor Serial).
2. No navegador do computador ou celular conectado à mesma rede Wi-Fi, acesse:
   - **`http://central.local`** (via mDNS — Windows 10/11, macOS, Linux com Avahi e iOS/Android modernos)
   - ou diretamente pelo IP da central, ex.: **`http://192.168.100.200`**
3. **Rede de emergência (Fallback AP):** se o Wi-Fi configurado estiver indisponível no boot, a central criará a rede **`Central-Broker-Setup`**. Conecte-se a ela e acesse **`http://192.168.4.1`**.

---

## Documentação Completa

- [Hardware, Pinout, MicroSD e Alimentação (`docs/HARDWARE.md`)](docs/HARDWARE.md)
- [Arquitetura do Sistema e Modularidade (`docs/ARCHITECTURE.md`)](docs/ARCHITECTURE.md)
- [API REST, Schema `layout.json` e Integração MQTT com ESP8266 (`docs/API_AND_MQTT.md`)](docs/API_AND_MQTT.md)
