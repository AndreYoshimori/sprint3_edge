# Sprint 3 — Edge: Detecção de “Bola na Trave” (IoT)

Prova de conceito simulada no **Wokwi**: um **ESP32** com **sensor inercial (IMU)** detecta o impacto da bola na trave, calcula **g_pico** (pico de aceleração) e **duração**, **classifica** a força do chute (**FRACO / MÉDIO / FORTE**) e envia **JSON via MQTT**. O **Node-RED** assina o tópico, transforma o JSON em objeto e atualiza um **dashboard** (medidor, contador, gráfico) — base para **automação** e **análise**.

## Integrantes
- André André Mateus Yoshimori - RM 563310
- Eduardo Francisco Mauro Gonçalves - RM 561969
- Ever Callisaya Amaru – RM 563971
- Gabriel Luchetta dos Santos - RM 561861
- Matheus Henrique Ferreira Camargo da Silva - RM 566232

## Objetivo do projeto
- Detectar “bolas na trave” com um dispositivo de borda.
- Publicar os eventos em **tempo real** via **MQTT**.
- Visualizar e contabilizar no **Node-RED** (dashboard).
- Oferecer dados para **automação** e **análise de desempenho**.

## Valor agregado
- **Monitoramento em tempo real** do treino/jogo.  
- **Automação** (alertas, registros, integrações).  
- **Análise de dados** (força, duração do impacto, histórico, contagem).

## Arquitetura (resumo)
- Dispositivo (Wokwi: ESP32 + IMU) publica **JSON** em `campo/trave/impacto`.
- **MQTT Broker** (`test.mosquitto.org:1883`) repassa aos assinantes.
- **Node-RED** consome o tópico, faz parse do JSON e atualiza o **dashboard**.
- (Opcional) **Relay**: republica em `campo/trave/impacto/relay` para apps/celular.

## Tópicos MQTT
- **Dados**: `campo/trave/impacto`  
- **Status (LWT, retained)**: `campo/trave/status`  
- **Relay (opcional)**: `campo/trave/impacto/relay`

## Exemplo de payload
```json```
{
  "g_pico": 2.46,
  "duracao_ms": 860,
  "categoria": "MEDIO",
  "chute_forte": false,
  "bolas_na_trave": 7,
  "contagem_fracos": 0,
  "contagem_medios": 7,
  "contagem_fortes": 0
}

## Recursos necessários
- **Wokwi** (ESP32 DevKit + IMU/MPU6050)
- **Node-RED** com a paleta `node-red-dashboard`
- **Broker MQTT** público `test.mosquitto.org:1883`
- **Bibliotecas no Wokwi**:
  - PubSubClient
  - Adafruit MPU6050
  - Adafruit Unified Sensor
- (Opcional) **mosquitto\_clients** para testar via terminal (`mosquitto_pub`, `mosquitto_sub`)

## Instruções de uso (rápido)

### 1) Wokwi
- Abra o projeto do ESP32 com IMU.
- Conexões I²C: `SDA = 21`, `SCL = 22` (no Wokwi: `esp:21` → `imu:SDA`, `esp:22` → `imu:SCL`).
- Alimente a IMU: `3V3` e `GND`.
- Wi-Fi: SSID **`Wokwi-GUEST`** (sem senha).
- Adicione as bibliotecas: **PubSubClient**, **Adafruit MPU6050**, **Adafruit Unified Sensor**.
- Rode a simulação e **mexa a IMU** para gerar impactos.

### 2) Node-RED
- Instale a paleta **`node-red-dashboard`** (Menu → *Manage palette* → *Install*).
- Importe o flow (Menu → *Import*):  
  `node-red/edgefut_mqtt_relay_dashboard.json` (ou o *minimal* para teste).
- Configure o broker **`test.mosquitto.org:1883`** no nó MQTT.
- Clique **Deploy** e abra **`http://localhost:1880/ui`**.

### 3) Verificar
- No **Dashboard** devem aparecer:
  - **`g_pico`** (medidor),
  - **`categoria`** (texto FRACO/MÉDIO/FORTE),
  - **`bolas_na_trave`** (contador),
  - **gráfico** em tempo real do histórico de `g_pico`.
- No painel **Debug** do Node-RED, veja o **JSON** chegando do tópico `campo/trave/impacto`.

## Parâmetros ajustáveis (firmware)
- `limiar_g`: limiar para começar a contar impacto (padrão 2.0 g)
- `corte_medio_g` / `corte_forte_g`: cortes por pico de aceleração
- `corte_medio_ms` / `corte_forte_ms`: cortes por duração do impacto
- `tempo_queda_ms`: janela para encerrar o evento após queda do sinal
- `tempo_bloqueio_ms`: evita eventos duplicados (debounce)

## Estrutura do repositório
sprint3_edge/
├── README.md
├── firmware/
│ └── esp32_mpu6050_mqtt/
│ └── sketch.ino
├── hardware/
│ └── wokwi/
│ └── diagram.json
├── node-red/
│ ├── edgefut_mqtt_relay_dashboard.json
│ └── minimal_mqtt_debug.json
├── tools/
│ └── sample_impact_messages.jsonl
└── .gitignore

## Teste rápido via terminal (opcional)
Assine o tópico e publique um exemplo para ver o dashboard reagir.

```bash
# Assinar (ver mensagens chegando)
mosquitto_sub -h test.mosquitto.org -t "campo/trave/impacto" -v

# Publicar um evento de teste
mosquitto_pub -h test.mosquitto.org -t "campo/trave/impacto" \
  -m '{"g_pico":2.46,"duracao_ms":860,"categoria":"MEDIO","chute_forte":false,"bolas_na_trave":7,"contagem_fracos":0,"contagem_medios":7,"contagem_fortes":0}'

