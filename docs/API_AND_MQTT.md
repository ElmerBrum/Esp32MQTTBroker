# API REST, Schema do Layout e Integração MQTT

Este guia documenta todos os endpoints HTTP servidos na porta `:80` (`http://central.local`), o formato completo do arquivo `/config/layout.json`, o funcionamento do broker MQTT embarcado (`:1883`) e o passo a passo para apontar o sensor **`Controladora-de-umidade`** (ESP8266) para esta central.

---

## 1. Autenticação Web e Endpoints da API REST

O painel web (`GET /`) e todos os endpoints `/api/*` (exceto `/api/login` e `/api/logout`) exigem sessão autenticada via cookie `HttpOnly` (`hub_session`, validade padrão de `24h`, até `4` sessões simultâneas em RAM).

- **Credenciais padrão** (configuráveis em `firmware/central_hub/config.h`, namespace `HubAuthConfig`):
  - **Usuário:** `admin`
  - **Senha:** `dogmeat`
- Requisições não autenticadas a `GET /` recebem redirecionamento `302` para `/login`; chamadas a `/api/*` sem sessão válida retornam `401 Unauthorized` (`{"error":"Nao autenticado"}`).

Todos os endpoints da API respondem em `application/json` (exceto `/api/export.csv`, que responde em `text/csv`).

| Método | Rota | Auth | Descrição |
| :--- | :--- | :---: | :--- |
| `GET` | `/login` | Pública | Página HTML de login (redireciona `302` para `/` se já autenticado) |
| `POST` | `/api/login` | Pública | Autentica `{"username","password"}` e define o cookie `hub_session` |
| `POST` | `/api/logout` | Pública | Revoga a sessão atual e limpa o cookie `hub_session` |
| `GET` | `/` | Sessão | Dashboard web principal (redireciona `302` para `/login` sem sessão) |
| `GET` | `/api/status` | Sessão | Saúde do sistema, Wi-Fi/mDNS/NTP, MicroSD/LittleFS, heap, PSRAM e contadores MQTT |
| `GET` | `/api/topics` | Sessão | Lista todos os tópicos descobertos automaticamente pelo `SensorRegistry` e seus campos JSON |
| `GET` | `/api/layout` | Sessão | Retorna a configuração atual de tela e widgets (`/config/layout.json`) |
| `POST` | `/api/layout` | Sessão | Valida, salva `/config/layout.json` e aplica imediatamente no display e na web |
| `GET` | `/api/widgets/live` | Sessão | Valores ao vivo extraídos para cada widget configurado, incluindo alertas e flag *stale* |
| `GET` | `/api/history` | Sessão | Consulta série histórica (até `240` pontos) armazenada em `/history/YYYY-MM-DD.jsonl` |
| `GET` | `/api/export.csv` | Sessão | Exporta registros históricos em formato CSV para download |
| `POST` | `/api/display/brightness` | Sessão | Ajusta o brilho PWM do backlight (`5` a `100%`) |
| `POST` | `/api/display/page` | Sessão | Altera a página ativa exibida na tela física 4.3" |

### 1.0 Autenticação (`/login`, `/api/login`, `/api/logout`)

- `POST /api/login`: recebe `{"username":"admin","password":"dogmeat"}`. Em caso de sucesso retorna `200 {"ok":true}` com cabeçalho `Set-Cookie: hub_session=<token>; Path=/; HttpOnly; SameSite=Lax; Max-Age=86400`. Em caso de credenciais inválidas retorna `401 {"error":"Usuario ou senha invalidos"}`.
- `POST /api/logout`: revoga o token da sessão atual no `AuthManager`, limpa o cookie (`Max-Age=0`) e retorna `200 {"ok":true}`.

### 1.1 `GET /api/status`

Retorna o estado em tempo real (`HubRuntimeStatus` em `HubModels.h`).

```json
{
  "firmware": "1.0.0",
  "board": "JC4827W543 (ESP32-S3)",
  "uptimeSeconds": 4320,
  "freeHeapBytes": 182400,
  "freePsramBytes": 7940210,
  "totalMqttMessages": 148,
  "trackedTopicCount": 7,
  "activePage": 0,
  "totalPages": 2,
  "network": {
    "wifiConnected": true,
    "apModeActive": false,
    "ntpSynced": true,
    "ipAddress": "192.168.100.200",
    "ssid": "SUA_REDE_WIFI",
    "mdnsHost": "central.local",
    "rssiDbm": -54
  },
  "storage": {
    "sdMounted": true,
    "littleFsMounted": true,
    "sdTotalBytes": 15931539456,
    "sdUsedBytes": 2457600,
    "recordsWritten": 148
  }
}
```

### 1.2 `GET /api/topics`

Lista os snapshots mantidos pelo `SensorRegistry` (até `48` tópicos, `16` campos por tópico).

```json
{
  "topics": [
    {
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "rawPayload": "{\"device_id\":\"esp8266-umidade-01\",\"temperature_c\":24.35,\"humidity_pct\":58.2,\"battery\":{\"voltage_v\":3.92,\"percentage\":76}}",
      "discoveredFields": [
        "device_id",
        "firmware",
        "sensor_ok",
        "temperature_c",
        "humidity_pct",
        "battery.voltage_v",
        "battery.percentage",
        "battery.low",
        "battery.critical",
        "battery.adc_raw",
        "wifi_rssi_dbm"
      ],
      "lastSeenEpoch": 1777582800,
      "lastSeenMillis": 4310500,
      "messageCount": 24
    }
  ]
}
```

### 1.3 `GET /api/layout` e `PUT` / `POST /api/layout`

Lê ou atualiza a configuração completa (`HubLayoutConfig`), persistida em `/config/layout.json`. O schema detalhado está na [Seção 2](#2-schema-do-configlayoutjson).

### 1.4 `GET /api/widgets/live`

Retorna o valor atual extraído para cada widget definido no layout, acompanhado do status de validade, alerta (`minAlert`/`maxAlert`) e idade da leitura (marcada como antiga após `900 s` / 15 minutos).

```json
{
  "activePage": 0,
  "totalPages": 1,
  "widgets": [
    {
      "id": "w_temp_01",
      "title": "Temperatura",
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "jsonPath": "temperature_c",
      "unit": "C",
      "found": true,
      "isNumeric": true,
      "numericValue": 24.35,
      "textValue": "24.35",
      "stale": false,
      "alert": false,
      "lastSeenEpoch": 1777582800
    }
  ]
}
```

### 1.5 `GET /api/history`

Consulta pontos históricos gravados no MicroSD (`/history/YYYY-MM-DD.jsonl`), limitados a no máximo **`240` pontos** (`HubLimits::MAX_HISTORY_RESPONSE_POINTS`) com amostragem/recorte para manter o gráfico fluido no navegador.

**Parâmetros de query típicos:**
- `topic`: tópico MQTT completo (ex.: `sensors/humidity/esp8266-umidade-01/telemetry`)
- `field` (ou `jsonPath`): caminho JSON do campo numérico (ex.: `temperature_c` ou `battery.voltage_v`; vazio para valor bruto)
- `date` (opcional): data no formato `YYYY-MM-DD` (padrão: data atual)
- `hours` / `limit` (opcional): janela temporal ou limite de pontos (máx. `240`)

```json
{
  "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
  "jsonPath": "humidity_pct",
  "points": [
    { "timestamp": 1777581000, "value": 58.1 },
    { "timestamp": 1777581300, "value": 58.4 }
  ]
}
```

### 1.6 `GET /api/export.csv`

Exporta os dados históricos do MicroSD em formato CSV (`Content-Type: text/csv`) compatível com Excel, LibreOffice Calc, Google Sheets e Python/Pandas.

**Parâmetros de query:** mesmos filtros de `/api/history` (`date`, `topic`, `field`/`jsonPath`).

```csv
timestamp,iso_time,topic,field,value
1777581000,2026-05-01T10:30:00-03:00,sensors/humidity/esp8266-umidade-01/telemetry,humidity_pct,58.10
1777581300,2026-05-01T10:35:00-03:00,sensors/humidity/esp8266-umidade-01/telemetry,humidity_pct,58.40
```

### 1.7 `POST /api/display/brightness`

Ajusta imediatamente o brilho PWM do backlight (`GPIO 1`, intervalo válido `5` a `100`) e atualiza `display.brightnessPct`.

```json
{
  "brightnessPct": 75
}
```

### 1.8 `POST /api/display/page`

Seleciona manualmente a página ativa na tela física (`0` até `totalPages - 1`), ou permite avançar/voltar página pelo dashboard web.

```json
{
  "page": 1
}
```

---

## 2. Schema do `/config/layout.json`

O arquivo `/config/layout.json` espelha diretamente as estruturas `HubLayoutConfig`, `DisplaySettings` e `WidgetConfig` definidas em [`firmware/central_hub/src/models/HubModels.h`](../firmware/central_hub/src/models/HubModels.h).

### Campos de `display` (`DisplaySettings`)

| Campo | Tipo | Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `title` | `string` | `"Central IoT"` | Título exibido na barra superior do display e da web |
| `gridCols` | `uint8` | `2` | Número de colunas por página na tela 480×272 (`1`, `2` ou `3`) |
| `gridRows` | `uint8` | `2` | Número de linhas por página na tela 480×272 (`1` ou `2`) |
| `pageRotateSeconds` | `uint16` | `10` | Intervalo de rotação automática de páginas em segundos (`0` = página fixa) |
| `brightnessPct` | `uint8` | `85` | Brilho PWM do backlight (`5` a `100`) |
| `rotation` | `uint8` | `0` | Orientação da tela (`0` = paisagem padrão, `2` = rotacionado 180°) |

### Campos de cada item em `widgets` (`WidgetConfig`, máx. `24`)

| Campo | Tipo | Padrão | Descrição |
| :--- | :--- | :---: | :--- |
| `id` | `string` | — | Identificador único do widget (ex.: `"w_temp_01"`) |
| `title` | `string` | — | Rótulo exibido no card (ex.: `"Temperatura"`) |
| `topic` | `string` | — | Tópico MQTT exato monitorado |
| `jsonPath` | `string` | `""` | Caminho da chave JSON com notação por ponto (ex.: `"battery.voltage_v"`) ou `""` para payload bruto |
| `unit` | `string` | `""` | Unidade exibida após o valor (ex.: `"C"`, `"%"`, `"V"`, `"ppm"`) |
| `colorHex` | `string` | `"#38bdf8"` | Cor hexadecimal de destaque do card |
| `decimals` | `uint8` | `2` | Casas decimais para valores numéricos |
| `page` | `uint8` | `0` | Página da tela física onde o card aparece (`0..N`) |
| `order` | `uint8` | `0` | Ordem de exibição dentro da página |
| `showOnScreen` | `bool` | `true` | Exibe o widget no display físico 4.3" |
| `showOnWeb` | `bool` | `true` | Exibe o widget no dashboard web |
| `hasMinAlert` | `bool` | `false` | Ativa alerta visual quando `valor < minAlert` |
| `minAlert` | `float` | `0.0` | Limiar mínimo de alerta |
| `hasMaxAlert` | `bool` | `false` | Ativa alerta visual quando `valor > maxAlert` |
| `maxAlert` | `float` | `0.0` | Limiar máximo de alerta |

### Exemplo completo de `/config/layout.json`

```json
{
  "display": {
    "title": "Central IoT",
    "gridCols": 2,
    "gridRows": 2,
    "pageRotateSeconds": 10,
    "brightnessPct": 85,
    "rotation": 0
  },
  "widgets": [
    {
      "id": "w_temp_01",
      "title": "Temperatura",
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "jsonPath": "temperature_c",
      "unit": "C",
      "colorHex": "#fb923c",
      "decimals": 1,
      "page": 0,
      "order": 0,
      "showOnScreen": true,
      "showOnWeb": true,
      "hasMinAlert": false,
      "minAlert": 0.0,
      "hasMaxAlert": true,
      "maxAlert": 35.0
    },
    {
      "id": "w_hum_01",
      "title": "Umidade",
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "jsonPath": "humidity_pct",
      "unit": "%",
      "colorHex": "#38bdf8",
      "decimals": 1,
      "page": 0,
      "order": 1,
      "showOnScreen": true,
      "showOnWeb": true,
      "hasMinAlert": true,
      "minAlert": 30.0,
      "hasMaxAlert": true,
      "maxAlert": 75.0
    },
    {
      "id": "w_bat_v_01",
      "title": "Bateria (V)",
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "jsonPath": "battery.voltage_v",
      "unit": "V",
      "colorHex": "#4ade80",
      "decimals": 2,
      "page": 0,
      "order": 2,
      "showOnScreen": true,
      "showOnWeb": true,
      "hasMinAlert": true,
      "minAlert": 3.45,
      "hasMaxAlert": false,
      "maxAlert": 0.0
    },
    {
      "id": "w_bat_pct_01",
      "title": "Bateria (%)",
      "topic": "sensors/humidity/esp8266-umidade-01/telemetry",
      "jsonPath": "battery.percentage",
      "unit": "%",
      "colorHex": "#a78bfa",
      "decimals": 0,
      "page": 0,
      "order": 3,
      "showOnScreen": true,
      "showOnWeb": true,
      "hasMinAlert": true,
      "minAlert": 20.0,
      "hasMaxAlert": false,
      "maxAlert": 0.0
    }
  ]
}
```

---

## 3. Especificações do Broker MQTT Embarcado

- **Porta:** `1883` (TCP, sem TLS — pensado para rede local LAN).
- **Autenticação:** opcional, definida em `firmware/central_hub/secrets.h` (`HubSecrets::MQTT_USERNAME` e `HubSecrets::MQTT_PASSWORD`). Se deixados vazios (`""`), qualquer sensor da rede local pode publicar sem credenciais.
- **Tamanho máximo de payload:** `1024` bytes (`HubLimits::MAX_PAYLOAD_BYTES`).
- **Formatos aceitos:**
  - **JSON (recomendado):** permite agrupar várias métricas em uma única publicação, reduzindo tempo de rádio em sensores a bateria. Campos aninhados são acessados por notação com ponto (ex.: `battery.voltage_v`).
  - **Valor bruto (número ou texto):** ideal para tópicos individuais (ex.: `sensors/humidity/esp8266-umidade-01/temperature` com payload `24.35`), configurando `jsonPath: ""` no widget.

---

## 4. Passo a Passo: Integrando a `Controladora-de-umidade` (ESP8266)

O sensor existente no projeto irmão **`Controladora-de-umidade`** (Wemos D1 Mini + AHT10 + monitoramento de bateria 18650 em Deep Sleep) já publica telemetria compatível com este broker. Siga os passos abaixo para conectá-lo diretamente ao JC4827W543:

### Passo 1 — Fixar o IP da Central JC4827W543 (Recomendado)

Sensores ESP8266 em Deep Sleep acordam, conectam-se ao Wi-Fi, publicam e voltam a dormir em poucos segundos. Usar um **IP estático** (em vez de mDNS) evita atrasos de resolução de nome no `PubSubClient` e economiza bateria.

Em `Central-Broker-JC4827W543/firmware/central_hub/secrets.h`, configure um IP fixo livre na sua rede (ou faça reserva de DHCP no roteador):

```cpp
namespace HubSecrets {
constexpr const char* WIFI_SSID = "SUA_REDE_WIFI";
constexpr const char* WIFI_PASSWORD = "SUA_SENHA_WIFI";
constexpr const char* MDNS_HOSTNAME = "central";

constexpr bool USE_STATIC_IP = true;
constexpr uint8_t STATIC_IP[4] = {192, 168, 100, 200};
constexpr uint8_t GATEWAY_IP[4] = {192, 168, 100, 1};
constexpr uint8_t SUBNET_MASK[4] = {255, 255, 255, 0};
constexpr uint8_t DNS_IP[4] = {192, 168, 100, 1};

constexpr const char* MQTT_USERNAME = "";
constexpr const char* MQTT_PASSWORD = "";
}  // namespace HubSecrets
```

Grave o firmware na central e anote o IP exibido na barra superior do display (ou no Monitor Serial).

### Passo 2 — Apontar o ESP8266 (`Controladora-de-umidade`) para o novo Broker

Abra o arquivo `Controladora-de-umidade/firmware/humidity_monitor/secrets.h` e atualize `Secrets::MQTT_HOST` para o IP da central JC4827W543:

```cpp
namespace Secrets {
constexpr const char* WIFI_SSID = "SUA_REDE_WIFI";
constexpr const char* WIFI_PASSWORD = "SUA_SENHA_WIFI";

// Aponte para o IP da central JC4827W543
constexpr const char* MQTT_HOST = "192.168.100.200";
constexpr uint16_t MQTT_PORT = 1883;
constexpr const char* MQTT_USERNAME = "";  // Deve coincidir com o JC4827W543
constexpr const char* MQTT_PASSWORD = "";

constexpr const char* DEVICE_ID = "esp8266-umidade-01";
constexpr const char* MQTT_BASE_TOPIC = "sensors/humidity";
}  // namespace Secrets
```

### Passo 3 — Recompilar e gravar o ESP8266

No repositório `Controladora-de-umidade`:

```bash
./scripts/build.sh all
```

*(Lembre-se de desconectar a chave da bateria e o jumper `D0-RST` do Wemos D1 Mini durante o upload.)*

### Passo 4 — Confirmar a autodescoberta na Central

Assim que o ESP8266 completar o primeiro ciclo de leitura, ele publicará automaticamente no broker do JC4827W543:

- **Tópico JSON consolidado:** `sensors/humidity/esp8266-umidade-01/telemetry`
  - `temperature_c` — Temperatura em °C
  - `humidity_pct` — Umidade relativa em %
  - `battery.voltage_v` — Tensão da bateria Li-Ion em V
  - `battery.percentage` — Carga estimada em %
  - `battery.low` / `battery.critical` — Flags booleanas de proteção
  - `wifi_rssi_dbm` — Sinal Wi-Fi em dBm
- **Tópicos individuais (payload bruto):**
  - `sensors/humidity/esp8266-umidade-01/temperature`
  - `sensors/humidity/esp8266-umidade-01/humidity`
  - `sensors/humidity/esp8266-umidade-01/battery/voltage`
  - `sensors/humidity/esp8266-umidade-01/battery/percentage`
  - `sensors/humidity/esp8266-umidade-01/status` (`ok`, `low_battery` ou `critical_battery`)

### Passo 5 — Montar os Widgets no Dashboard Web

1. Acesse **`http://central.local`** (ou `http://<IP_DA_CENTRAL>`).
2. Abra a aba de **Tópicos Descobertos** e verifique `sensors/humidity/esp8266-umidade-01/telemetry`.
3. Crie seus widgets diretamente a partir dos campos descobertos (`temperature_c`, `humidity_pct`, `battery.voltage_v`, `battery.percentage`) — por exemplo, configurando alerta mínimo de bateria em `3.45 V` (mesmo limiar `LOW_BATTERY_WARNING_VOLTS` do ESP8266).
4. Clique em **Salvar Layout**: os 4 cards aparecerão imediatamente na tela 4.3" do JC4827W543 e os dados começarão a ser registrados no histórico diário do MicroSD.
