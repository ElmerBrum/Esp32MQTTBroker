# Arquitetura do Sistema — Central Broker JC4827W543

A **Central Broker JC4827W543** é um hub IoT autônomo baseado em **ESP32-S3** que concentra, em um único dispositivo físico, quatro papéis essenciais:

1. **Broker MQTT embarcado** (`PicoMQTT` na porta `:1883`) para receber telemetria de sensores Wi-Fi da rede local sem depender de Raspberry Pi, PC ligado ou nuvem.
2. **Registro dinâmico de tópicos (`SensorRegistry`)** com autodescoberta de tópicos MQTT e campos JSON aninhados.
3. **Persistência local (`StorageManager`)** de layout e séries históricas diárias em cartão MicroSD (com fallback automático em LittleFS).
4. **Dupla interface de visualização:** display físico TFT 4.3" (`480 × 272` QSPI) e dashboard web SPA responsivo (`http://central.local`, porta `:80`).

---

## 1. Diagrama de Arquitetura

```mermaid
flowchart LR
    subgraph Sensores["Sensores na Rede Local (Wi-Fi 2.4 GHz)"]
        S1["Controladora-de-umidade<br/>(ESP8266 + AHT10)"]
        S2["Futuros Sensores<br/>(ESP32 / ESP8266 / MQTT)"]
    end

    subgraph Hub["Central Broker — ESP32-S3 (JC4827W543)"]
        MQTT["Embedded PicoMQTT Broker<br/>(TCP :1883)"]
        REG["SensorRegistry<br/>(Ate 48 topicos / 16 campos JSON)"]
        STOR["StorageManager<br/>(MicroSD FAT32 + Fallback LittleFS)"]
        DISP["DisplayRenderer<br/>(NV3041A 480x272 QSPI — 1 Hz)"]
        WEB["WebServerService<br/>(SPA + API REST :80)"]
        NET["Network & NTP<br/>(Wi-Fi STA / AP / mDNS / UTC-3)"]
    end

    subgraph Storage["Armazenamento Persistente"]
        SD_HIST["/history/YYYY-MM-DD.jsonl"]
        SD_CFG["/config/layout.json"]
    end

    subgraph Clientes["Usuarios e Visualizacao"]
        LCD["Tela Fisica 4.3&quot;<br/>(Sem Touch)"]
        BROWSER["Navegador Web<br/>(http://central.local)"]
    end

    S1 -->|"MQTT Publish :1883"| MQTT
    S2 -->|"MQTT Publish :1883"| MQTT

    MQTT -->|"Callback de mensagem"| REG
    MQTT -->|"Registro historico"| STOR

    STOR <--> SD_CFG
    STOR <--> SD_HIST

    REG -->|"Leituras ao vivo"| DISP
    STOR -->|"Layout e widgets"| DISP
    NET -->|"Status Wi-Fi / Hora NTP"| DISP

    REG -->|"Topicos e valores"| WEB
    STOR <-->|"Layout, historico e CSV"| WEB
    NET -->|"Status de rede"| WEB

    DISP -->|"QSPI + PWM Backlight"| LCD
    WEB <-->|"HTTP / JSON / CSV"| BROWSER
```

---

## 2. Componentes Principais

### 2.1 Broker MQTT Embarcado (`PicoMQTT`)
- Escuta na porta padrão **TCP `1883`** (`HubLimits::MQTT_BROKER_PORT`).
- Aceita conexões anônimas ou autenticadas por usuário e senha (`HubSecrets::MQTT_USERNAME` / `MQTT_PASSWORD`).
- Intercepta cada publicação recebida (payload de até `1024` bytes, `HubLimits::MAX_PAYLOAD_BYTES`) e encaminha imediatamente para o `SensorRegistry` e para o `StorageManager`.

### 2.2 `SensorRegistry` (Autodescoberta de Sensores)
- Mantém em memória um catálogo de até **`48` tópicos rastreados** (`HubLimits::MAX_TRACKED_TOPICS`), cada um armazenado em um `TopicSnapshot`.
- Quando um payload é JSON válido, percorre recursivamente o objeto e extrai até **`16` campos por tópico** (`HubLimits::MAX_FIELDS_PER_TOPIC`), utilizando notação com ponto para objetos aninhados (por exemplo: `temperature_c`, `humidity_pct`, `battery.voltage_v`, `battery.percentage`).
- Quando o payload é texto ou número simples (ex.: `"24.50"` ou `"ok"`), o valor pode ser consumido diretamente usando `jsonPath = ""`.
- Rastreia `lastSeenEpoch`, `lastSeenMillis` e `messageCount`. Leituras sem atualização há mais de **15 minutos** (`STALE_READING_SECONDS = 900`) são sinalizadas como antigas (*stale*) para o usuário identificar sensores desconectados ou sem bateria.

### 2.3 `StorageManager` (MicroSD + Fallback LittleFS)
- **Prioridade MicroSD (SPI 16 MHz):** grava a configuração em `/config/layout.json` e acrescenta eventos de telemetria em arquivos diários `/history/YYYY-MM-DD.jsonl` (formato *JSON Lines*, resistente a quedas de energia e fácil de filtrar por data).
- **Fallback em LittleFS:** caso não haja cartão MicroSD montado, mantém `/config/layout.json` na Flash interna para que o dashboard e os widgets continuem funcionando sem perda de configuração.
- **Consultas otimizadas:** retorna até `240` pontos por série histórica (`HubLimits::MAX_HISTORY_RESPONSE_POINTS`) para renderização leve de gráficos no navegador, além de gerar exportação direta em CSV (`/api/export.csv`).

### 2.4 `DisplayRenderer` (Tela Física 480×272 QSPI)
- Aciona o controlador **NV3041A** via `GFX Library for Arduino` (`Arduino_GFX`) em modo paisagem (`rotation = 0` ou `2` para 180°).
- Atualiza a tela periodicamente a cada **1 segundo** (`DISPLAY_REFRESH_INTERVAL_MS = 1000`) com:
  - Barra superior com título (`DisplaySettings::title`), relógio sincronizado via NTP (fuso de Brasília UTC-3 via `pool.ntp.org` / `a.st1.ntp.br`), status Wi-Fi/IP, estado do MicroSD e indicador de página.
  - Grade configurável (`1..3` colunas × `1..2` linhas por página) exibindo cards coloridos (`colorHex`) com valor formatado (`decimals`), unidade (`unit`) e destaque visual quando algum limiar (`minAlert` / `maxAlert`) é violado ou a leitura fica antiga.
  - Rotação automática entre páginas a cada `pageRotateSeconds` segundos (ou página fixa quando `0`, controlável pela web via `/api/display/page`).
- Como a placa **JC4827W543N não possui touch**, toda a configuração visual, seleção de página manual e ajuste de brilho é feita de forma prática pela interface web.

### 2.5 `WebServerService` (SPA `:80` + API REST)
- Serve uma aplicação web moderna em página única (SPA) embarcada diretamente no firmware, acessível via `http://central.local` ou pelo IP da placa.
- Expõe endpoints REST JSON/CSV para monitorar saúde do sistema, inspecionar tópicos descobertos em tempo real, montar/editar widgets, visualizar gráficos históricos, exportar CSV e controlar brilho/página do display.

### 2.6 Rede, Resiliência e Fallback AP
- Conecta-se à rede Wi-Fi 2.4 GHz configurada em `secrets.h` (timeout inicial de `15 s`, `WIFI_CONNECT_TIMEOUT_MS`), com suporte opcional a **IP estático** (`USE_STATIC_IP = true`, recomendado para que sensores em Deep Sleep encontrem o broker instantaneamente).
- Registra hostname mDNS `central.local` (`HubSecrets::MDNS_HOSTNAME`).
- Se o Wi-Fi cair, tenta reconectar automaticamente a cada `30 s` (`WIFI_RECONNECT_INTERVAL_MS`).
- Caso não consiga conectar no boot, ativa a rede Access Point de emergência **`Central-Broker-Setup`** (`HubSecrets::FALLBACK_AP_SSID`) para diagnóstico e acesso local.

---

## 3. Modularidade em Tempo de Execução (Zero Reflash para Novos Sensores)

Um dos objetivos centrais desta arquitetura é **nunca precisar editar código C++, recompilar ou regravar o firmware da central ao adicionar novos sensores**.

O ciclo de expansão funciona inteiramente em *runtime*:

1. **Publique de qualquer dispositivo:** configure um novo ESP8266, ESP32, sensor Tasmota/ESPHome ou script Python para publicar em qualquer tópico MQTT no IP da central (porta `1883`) — seja um JSON estruturado (ex.: `casa/sala/ar` com `{"co2_ppm": 610, "temp": 23.4}`) ou um valor bruto (ex.: `casa/caixa_dagua/nivel` com `78`).
2. **Autodescoberta imediata:** na primeira mensagem recebida, o `SensorRegistry` cataloga o tópico e extrai automaticamente todos os nomes de campos JSON (disponíveis em `GET /api/topics` e na aba de tópicos do dashboard web).
3. **Criação de widgets pelo navegador:** abra `http://central.local`, escolha o tópico e o campo descoberto, defina título, unidade, cor, casas decimais, página da tela e alertas mínimo/máximo (até **`24` widgets** simultâneos, `HubLimits::MAX_WIDGETS`).
4. **Aplicação instantânea e persistência:** ao salvar, a interface envia o novo JSON para `/api/layout`, o `StorageManager` persiste em `/config/layout.json` e o `DisplayRenderer` redesenha a tela 4.3" imediatamente — sem reiniciar a central e sem perder o histórico gravado.
