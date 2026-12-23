# Hardware e Pinagem — Guition JC4827W543N (ESP32-S3)

Este documento detalha as especificações de hardware, o mapeamento completo de pinos (compatível com [`firmware/central_hub/config.h`](../firmware/central_hub/config.h)), recomendações para o cartão MicroSD, requisitos de alimentação USB-C e procedimentos de gravação (boot/flash) da placa **Guition JC4827W543N** (variante **sem touch**).

---

## 1. Especificações Técnicas

| Componente | Especificação |
| :--- | :--- |
| **Placa** | Guition JC4827W543N (sem painel touch) |
| **Microcontrolador** | ESP32-S3-WROOM-1 (Dual-core Xtensa LX7 até 240 MHz) |
| **Conectividade** | Wi-Fi 2.4 GHz (802.11 b/g/n) + Bluetooth 5.0 LE |
| **PSRAM** | 8 MB Octal PSRAM (`PSRAM=opi`) |
| **Flash** | 4 MB (`FlashSize=4M` padrão no build; variantes de 16 MB aceitam `FlashSize=16M`) |
| **Display** | TFT LCD 4.3" — **480 × 272 px** (RGB565 16 bits) |
| **Controlador do Display** | **NV3041A** via barramento **QSPI** |
| **Backlight** | Controle PWM via `GPIO 1` (5 kHz, 8 bits, ajuste de 5% a 100%) |
| **Armazenamento Externo** | Slot MicroSD em barramento SPI dedicado (16 MHz) |
| **Armazenamento Fallback** | LittleFS na Flash interna (usado automaticamente se o MicroSD não estiver presente) |
| **Interface USB** | USB-C conectada ao USB Serial/JTAG nativo do ESP32-S3 (`VID:PID 303a:1001`) |
| **Taxa Serial** | `115200 bps` (`CDCOnBoot=cdc`) |

> **Nota sobre o FQBN (4 MB vs. 16 MB):** os scripts `scripts/build.sh` e `scripts/build.ps1` utilizam `FlashSize=4M` e `PartitionScheme=huge_app` por padrão para máxima compatibilidade. Caso sua placa possua módulo Flash de 16 MB e você queira aproveitar mais espaço para LittleFS, passe `-f` (Bash) ou `-Fqbn` (PowerShell) com `FlashSize=16M`:
> `esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=huge_app,CDCOnBoot=cdc`

---

## 2. Mapeamento de Pinos (Pinout)

Os pinos abaixo estão centralizados em `firmware/central_hub/config.h` (`DisplayPinConfig` e `SdCardPinConfig`).

### 2.1 Display NV3041A (QSPI)

| Função (`config.h`) | GPIO (ESP32-S3) | Observação |
| :--- | :---: | :--- |
| `DisplayPinConfig::QSPI_CS` | **GPIO 45** | Chip Select do controlador NV3041A |
| `DisplayPinConfig::QSPI_SCK` | **GPIO 47** | Clock QSPI |
| `DisplayPinConfig::QSPI_D0` | **GPIO 21** | Linha de dados QSPI D0 |
| `DisplayPinConfig::QSPI_D1` | **GPIO 48** | Linha de dados QSPI D1 |
| `DisplayPinConfig::QSPI_D2` | **GPIO 40** | Linha de dados QSPI D2 |
| `DisplayPinConfig::QSPI_D3` | **GPIO 39** | Linha de dados QSPI D3 |
| `DisplayPinConfig::RESET_PIN` | **-1** | `GFX_NOT_DEFINED` (reset controlado pelo hardware da placa) |
| `DisplayPinConfig::BACKLIGHT_PIN` | **GPIO 1** | PWM 5000 Hz / 8 bits (5% a 100%) |

### 2.2 Slot MicroSD (SPI Dedicado)

Na versão **JC4827W543N (sem touch)**, o leitor MicroSD utiliza pinos SPI próprios sem conflito com o barramento QSPI do display:

| Função (`config.h`) | GPIO (ESP32-S3) | Observação |
| :--- | :---: | :--- |
| `SdCardPinConfig::CS` | **GPIO 10** | Chip Select do cartão MicroSD |
| `SdCardPinConfig::SCK` | **GPIO 12** | Clock SPI (`CLK`, 8 MHz com fallback 4 MHz) |
| `SdCardPinConfig::MOSI` | **GPIO 11** | Master Out Slave In (`CMD`) |
| `SdCardPinConfig::MISO` | **GPIO 13** | Master In Slave Out (`D0`) |

### 2.3 Botão Físico Integrado (`SW1` / `BOOT`)

| Função (`config.h`) | GPIO (ESP32-S3) | Observação |
| :--- | :---: | :--- |
| `ButtonPinConfig::SW1_BOOT_PIN` | **GPIO 0** | Ativo em `LOW` (`INPUT_PULLUP`, debounce `50 ms`). Alterna **ligar/desligar a tela** (backlight PWM `0` + `NV3041A SLPIN`), mantendo Wi-Fi, Broker MQTT `:1883`, MicroSD e servidor Web `:80` ativos. |

---

## 3. Cartão MicroSD e Formatação (FAT32)

O cartão MicroSD é usado para persistir a configuração visual da central (`/config/layout.json`) e o histórico diário de telemetria (`/history/YYYY-MM-DD.jsonl`), permitindo consultas gráficas e exportação CSV mesmo após reinicializações.

### Boas práticas de formatação

1. **Sistema de arquivos obrigatório:** **FAT32** (exFAT e NTFS não são montados pela biblioteca `SD` padrão do Arduino-ESP32).
2. **Capacidade recomendada:** cartões de **4 GB a 32 GB** (SDHC, Classe 10 / U1 de boa procedência).
3. **Tamanho da unidade de alocação:** **32 KB** (ou padrão do formatador FAT32).
4. **Cartões maiores que 32 GB (SDXC):** o formatador padrão do Windows não oferece FAT32 para cartões > 32 GB. Caso utilize um cartão de 64 GB+, formate-o em FAT32 usando ferramentas como *Rufus*, *GUIFormat* ou `mkfs.vfat -F 32` no Linux/WSL.
5. **Inserção segura:** insira ou remova o cartão MicroSD **sempre com a placa desligada** (cabo USB-C desconectado) para evitar corrupção do sistema de arquivos.

### Estrutura de diretórios criada automaticamente

```text
/
├── config/
│   └── layout.json          # Configuracao de grade, brilho, rotacao e widgets
└── history/
    ├── 2026-05-01.jsonl     # Leituras diarias em JSON Lines (1 evento por linha)
    └── 2026-05-02.jsonl
```

> **Fallback automático:** se a placa ligar sem cartão MicroSD (ou com o cartão mal formatado), o `StorageManager` utiliza o **LittleFS** interno para manter `/config/layout.json` funcional. O status de montagem do SD e do LittleFS pode ser verificado na tela, no Serial Monitor ou em `GET /api/status`.

---

## 4. Requisitos de Alimentação (USB-C)

A combinação de **Wi-Fi ativo (Broker MQTT + Servidor HTTP)**, **display 4.3" com backlight alto** e **escritas no MicroSD** gera picos de corrente relevantes:

- **Fonte recomendada:** **5 V / ≥ 1 A** (idealmente **5 V / 2 A**, como carregador de smartphone de boa qualidade).
- **Cabo USB-C:** utilize cabo curto e de boa bitola que suporte **dados + alimentação** (cabos "somente carga" impedem a detecção da porta serial no computador).
- **Evite:** hubs USB passivos sem alimentação externa ou portas USB frontais antigas com queda de tensão. Subtensão causa reinícios inesperados (*brownout detector triggered*), falha na montagem do MicroSD ou tela piscando.
- **Dica de consumo:** reduzir o brilho do backlight para **60%–85%** pela interface web (`POST /api/display/brightness`) diminui aquecimento e consumo contínuo sem prejudicar a legibilidade.

---

## 5. Botões `BOOT` e `RST` (Gravação e Recuperação)

O ESP32-S3 utiliza a interface **USB Serial/JTAG nativa** (`CDCOnBoot=cdc`, `VID:PID 303a:1001`). Na maior parte das gravações, o `esptool` coloca a placa em modo de gravação automaticamente.

Caso o upload trave em `Connecting...` ou a porta serial desapareça (comum na primeira gravação de fábrica ou após firmware travado), force o modo bootloader manualmente:

1. **Mantenha pressionado** o botão **`BOOT`** (GPIO 0).
2. **Pressione e solte** o botão **`RST`** (Reset / EN) enquanto continua segurando `BOOT`.
3. **Solte** o botão **`BOOT`**.
4. Execute novamente o comando de upload (`./scripts/build.sh upload` ou `.\scripts\build.ps1 -Action upload -Port COMx`).
5. Ao concluir a gravação, pressione **`RST`** uma vez caso a placa não reinicie automaticamente.

### Observação importante para WSL2 (`usbipd-win`)

Quando o ESP32-S3 reinicia após o upload ou entra em modo bootloader manual, o controlador USB nativo pode **reenumerar** rapidamente no Windows, fazendo o `usbipd-win` desconectar o dispositivo do WSL2. Se a porta `/dev/ttyACM0` sumir após colocar em modo `BOOT` ou após gravar:

```powershell
# No PowerShell do Windows:
.\scripts\wsl-usb.ps1 -Action attach
```

Em seguida, rode o upload ou monitor normalmente no terminal WSL2.
