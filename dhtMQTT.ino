// Sketch: IoT DHT11 -> MQTT (ESP8266 / NodeMCU)
// Publica em test.mosquitto.org:1883
// Tópicos: mestrado/iot/aluno/Fabricio/temperatura
//         mestrado/iot/aluno/Fabricio/umidade
// Intervalo mínimo de publicação: 10 segundos

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ====== CONFIGURAÇÃO ======
const char* WIFI_SSID = "*****";
const char* WIFI_PASS = "*****";

const char* MQTT_BROKER = "test.mosquitto.org";
const uint16_t MQTT_PORT = 1883;


const char* TOPIC_TEMP = "mestrado/iot/aluno/Fabricio/temperatura";
const char* TOPIC_HUM  = "mestrado/iot/aluno/Fabricio/umidade";

#define DHTPIN D1    

#define DHTTYPE DHT11 
DHT dht(DHTPIN, DHTTYPE);

WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastPublish = 0;
const unsigned long PUBLISH_INTERVAL = 10000UL; // 10 segundos

void setupWiFi() {
  delay(10);
  Serial.print("Conectando em WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - start > 20000) { // 20s timeout
      Serial.println("\nFalha ao conectar no WiFi (timeout). Reiniciando...");
      ESP.restart();
    }
  }
  Serial.println("\nWiFi conectado");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void mqttReconnect() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao broker MQTT...");
    String clientId = "esp8266-client-";
    clientId += String(ESP.getChipId());
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("conectado");
    } else {
      Serial.print("Falha, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" tentando novamente em 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  setupWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi caiu, reconectando...");
    setupWiFi();
  }

  if (!mqttClient.connected()) {
    mqttReconnect();
  }
  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;

    float hum = dht.readHumidity();
    float temp = dht.readTemperature(); // Celsius

    // Verifica leitura válida
    if (isnan(hum) || isnan(temp)) {
      Serial.println("Falha na leitura do DHT");
    } else {
      // Converter para string (apenas número bruto, conforme enunciado)
   
      char bufTemp[16];
      char bufHum[16];
      dtostrf(temp, 4, 1, bufTemp); // largura 4, 1 casa decimal
      dtostrf(hum, 4, 1, bufHum);

      boolean okT = mqttClient.publish(TOPIC_TEMP, bufTemp);
      boolean okH = mqttClient.publish(TOPIC_HUM, bufHum);

      Serial.print("Publicado Temp: ");
      Serial.print(bufTemp);
      Serial.print(" -> ");
      Serial.println(TOPIC_TEMP);

      Serial.print("Publicado Hum: ");
      Serial.print(bufHum);
      Serial.print(" -> ");
      Serial.println(TOPIC_HUM);

      if (!okT || !okH) {
        Serial.println("Aviso: publicação falhou (broker ou conexão).");
      }
    }
  }
}
