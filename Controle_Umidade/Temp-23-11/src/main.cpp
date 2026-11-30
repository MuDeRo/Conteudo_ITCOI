#include <WiFi.h>
#include <PubSubClient.h>

#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

//==================== DHT ====================
#define DHTPIN 4
#define DHTTYPE DHT11

DHT_Unified dht(DHTPIN, DHTTYPE);
uint32_t delayMS;

//==================== WIFI ====================
const char* ssid = "CONECTA+";
const char* password = "senai512";

//==================== MQTT ====================
const char* mqtt_server = "192.168.0.116";
const int mqtt_port = 1883;
const char* mqtt_topic = "demori/temp";

WiFiClient espClient;
PubSubClient client(espClient);

//==============================================

void conectarWiFi() {
  Serial.print("Conectando ao WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void conectarMQTT() {

  while (!client.connected()) {

    Serial.print("Conectando ao MQTT...");

    String clientId = "ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" conectado!");
    } else {
      Serial.print(" erro: ");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  dht.begin();
  sensor_t sensor;

  dht.temperature().getSensor(&sensor);
  delayMS = sensor.min_delay / 1000;

  conectarWiFi();
  client.setServer(mqtt_server, mqtt_port);
}
 
void loop() {
  if (!client.connected()) {   
    conectarMQTT();
  }
  client.loop();
  delay(delayMS);

  sensors_event_t tempEvent, humEvent;
  dht.temperature().getEvent(&tempEvent);
  dht.humidity().getEvent(&humEvent);

  char json[100];

  float temperatura = isnan(tempEvent.temperature) ? -999 : tempEvent.temperature;

  float umidade = isnan(humEvent.relative_humidity) ? -999 : humEvent.relative_humidity;

  snprintf(
    json,
    sizeof(json),
    "{\"temperatura\": %.1f, \"humidity\": %.1f}",
    temperatura,
    umidade
  );

  Serial.println(json);
  
  if (client.publish(mqtt_topic, json)) {
    Serial.println("Mensagem publicada com sucesso ✅");
  } else {
    Serial.println("Falha ao publicar a mensagem ❌");
  }
  
 
}