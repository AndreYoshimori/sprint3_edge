#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_HOST = "test.mosquitto.org";
const uint16_t MQTT_PORT = 1883;
const char* TOPIC_IMPACTO = "campo/trave/impacto";
const char* TOPIC_STATUS  = "campo/trave/status";

WiFiClient espClient;
PubSubClient mqtt(espClient);

const float GRAVIDADE = 9.80665f;
float limiar_g = 2.0f;
float corte_medio_g = 2.20f;
float corte_forte_g = 2.40f;
unsigned int corte_medio_ms = 800;
unsigned int corte_forte_ms = 2000;

const uint16_t tempo_queda_ms = 15;
const uint16_t tempo_bloqueio_ms = 300;

enum Estado { ESPERA, IMPACTO };
Estado estado = ESPERA;

unsigned long inicio_impacto_ms = 0, ultima_acima_ms = 0, ultimo_evento_ms = 0;
float pico_g = 0.0f;

unsigned long bolas_na_trave = 0, total_fracos = 0, total_medios = 0, total_fortes = 0;

const char* classificar_chute(float pico_g_val, unsigned long duracao_ms) {
  if (pico_g_val >= corte_forte_g && duracao_ms >= corte_forte_ms) return "FORTE";
  if (pico_g_val >= corte_medio_g || duracao_ms >= corte_medio_ms) return "MEDIO";
  return "FRACO";
}

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
}

void conectarMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  while (!mqtt.connected()) {
    String cid = "edgefut-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    mqtt.connect(cid.c_str(), NULL, NULL, TOPIC_STATUS, 0, true, "{\"status\":\"offline\"}");
    if (!mqtt.connected()) delay(1000);
  }
  mqtt.publish(TOPIC_STATUS, "{\"status\":\"online\"}", true);
}

void publicarImpacto(float g_pico, unsigned long duracao_ms, const char* categoria) {
  char buf[256];
  const char* forte = (categoria[0] == 'F' && categoria[1] == 'O') ? "true" : "false";
  snprintf(buf, sizeof(buf),
    "{\"g_pico\":%.2f,\"duracao_ms\":%lu,\"categoria\":\"%s\",\"chute_forte\":%s,"
    "\"bolas_na_trave\":%lu,\"contagem_fracos\":%lu,\"contagem_medios\":%lu,\"contagem_fortes\":%lu}",
    g_pico, duracao_ms, categoria, forte,
    bolas_na_trave, total_fracos, total_medios, total_fortes);
  mqtt.publish(TOPIC_IMPACTO, buf);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!mpu.begin()) { while (1) { delay(1000); } }
  mpu.setAccelerometerRange(MPU6050_RANGE_16_G);
  mpu.setGyroRange(MPU6050_RANGE_2000_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_94_HZ);
  delay(100);
  conectarWiFi();
  conectarMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) conectarWiFi();
  if (!mqtt.connected()) conectarMQTT();
  mqtt.loop();

  sensors_event_t acel, giro, temp;
  mpu.getEvent(&acel, &giro, &temp);

  float ax = acel.acceleration.x, ay = acel.acceleration.y, az = acel.acceleration.z;
  float modulo_ms2 = sqrt(ax*ax + ay*ay + az*az);
  float modulo_g   = modulo_ms2 / GRAVIDADE;

  float alta_passagem_g = modulo_g - 1.0f;
  if (alta_passagem_g < 0) alta_passagem_g = 0;

  unsigned long agora = millis();

  switch (estado) {
    case ESPERA:
      if ((agora - ultimo_evento_ms) > tempo_bloqueio_ms && alta_passagem_g >= limiar_g) {
        estado = IMPACTO;
        inicio_impacto_ms = agora;
        ultima_acima_ms   = agora;
        pico_g            = alta_passagem_g;
      }
      break;

    case IMPACTO:
      if (alta_passagem_g > pico_g) pico_g = alta_passagem_g;
      if (alta_passagem_g >= limiar_g) ultima_acima_ms = agora;
      if ((agora - ultima_acima_ms) >= tempo_queda_ms) {
        unsigned long duracao_ms = agora - inicio_impacto_ms;
        ultimo_evento_ms = agora;
        estado = ESPERA;

        bolas_na_trave++;
        const char* categoria = classificar_chute(pico_g, duracao_ms);
        if (categoria[0] == 'F' && categoria[1] == 'O') total_fortes++;
        else if (categoria[0] == 'M')                   total_medios++;
        else                                            total_fracos++;

        publicarImpacto(pico_g, duracao_ms, categoria);
        pico_g = 0.0f;
      }
      break;
  }
}