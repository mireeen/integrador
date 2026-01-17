


#include <WiFi.h>
#include <ArduinoMqttClient.h>
#include <SSLClient.h>
#include <ArduinoJson.h>
#include "ca.h"   // Certificados raíz

// ========== CONFIGURACIÓN WIFI ==========
const char* ssid = "GL-MT300N-V2-496";        // ⚠️ CAMBIAR POR TU RED
const char* password = "goodlife"; // ⚠️ CAMBIAR POR TU CONTRASEÑA

// ========== CONFIGURACIÓN MQTT CON TLS ==========
const char* mqtt_server = "192.168.8.1";   // IP del GL.iNet
const int mqtt_port = 8883;                 // Puerto TLS
const char* mqtt_user = "grupo06";          // Usuario MQTT
const char* mqtt_pass = "parking";          // Contraseña MQTT
const char* mqtt_client_id = "ESP32_ParkingNavarra_TLS";

// ========== TOPICS MQTT ==========
const char* topic_sector_a = "grupo06/navarra/parking/sector/A";
const char* topic_sector_b = "grupo06/navarra/parking/sector/B";
const char* topic_sector_c = "grupo06/navarra/parking/sector/C";

// ========== ESTRUCTURA DE DATOS ==========
#define TOTAL_SPOTS 600  // Solo sectores A, B, C (sin especiales)
#define SECTOR_A_SIZE 200
#define SECTOR_B_SIZE 200
#define SECTOR_C_SIZE 200

// Array global: 0=libre, 1=ocupado
byte parkingSpots[TOTAL_SPOTS];

// Tipos de plazas especiales
// 0=normal, 1=eléctrica, 2=movilidad reducida
byte spotTypes[TOTAL_SPOTS];

// Índices de inicio de cada sector
#define SECTOR_A_START 0
#define SECTOR_B_START 200
#define SECTOR_C_START 400

// Plazas especiales
// Sector A (índices 0-199): Posiciones 19-23 = Movilidad reducida
// Sector C (índices 400-599): Posiciones 419-423 = Eléctricas
const int ELECTRIC_SPOTS[] = {419, 420, 421, 422, 423};
const int REDUCED_MOBILITY_SPOTS[] = {19, 20, 21, 22, 23};
#define NUM_ELECTRIC 5
#define NUM_REDUCED_MOBILITY 5

// ========== CLIENTES TLS ==========
WiFiClient wifiClient;
SSLClient sslClient(wifiClient, TAs, TAs_NUM, 25, 1);
MqttClient mqttClient(sslClient);

// ========== TIMING ==========
unsigned long lastUpdate = 0;
const long updateInterval = 5000; // Actualizar cada 5 segundos

// ========== FUNCIONES ==========

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("[WiFi] Conectando a ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("[WiFi] ✓ Conectado");
  Serial.print("[WiFi] IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect_mqtt() {
  while (!mqttClient.connected()) {
    Serial.print("[MQTT/TLS] Conectando a broker...");
    
    // Configurar autenticación
    mqttClient.setUsernamePassword(mqtt_user, mqtt_pass);
    
    if (mqttClient.connect(mqtt_server, mqtt_port)) {
      Serial.println(" ✓ Conectado con TLS");
    } else {
      Serial.print(" ✗ Error código: ");
      Serial.print(mqttClient.connectError());
      Serial.println(" - Reintentando en 5s...");
      delay(5000);
    }
  }
}

// Inicializa el parking con valores aleatorios
void initializeParking() {
  Serial.println("[Init] Inicializando 600 plazas (sectores A, B, C)...");
  
  // Inicializar todas las plazas como normales
  for (int i = 0; i < TOTAL_SPOTS; i++) {
    spotTypes[i] = 0; // 0 = normal
    // 60% probabilidad de estar ocupado al inicio
    parkingSpots[i] = (random(100) < 60) ? 1 : 0;
  }
  
  // Marcar plazas eléctricas (tipo 1)
  for (int i = 0; i < NUM_ELECTRIC; i++) {
    spotTypes[ELECTRIC_SPOTS[i]] = 1;
  }
  
  // Marcar plazas movilidad reducida (tipo 2)
  for (int i = 0; i < NUM_REDUCED_MOBILITY; i++) {
    spotTypes[REDUCED_MOBILITY_SPOTS[i]] = 2;
  }
  
  Serial.println("[Init] ✓ Parking inicializado");
  Serial.print("[Init] ✓ ");
  Serial.print(NUM_ELECTRIC);
  Serial.println(" plazas eléctricas configuradas");
  Serial.print("[Init] ✓ ");
  Serial.print(NUM_REDUCED_MOBILITY);
  Serial.println(" plazas movilidad reducida configuradas");
}

// Simula cambios aleatorios en el parking
void simulateChanges() {
  // Cambia entre 5 y 15 plazas aleatoriamente
  int changes = random(5, 15);
  
  for (int i = 0; i < changes; i++) {
    int spotIndex = random(TOTAL_SPOTS);
    parkingSpots[spotIndex] = !parkingSpots[spotIndex]; // Toggle estado
  }
  
  Serial.print("[Sim] Cambiados ");
  Serial.print(changes);
  Serial.println(" espacios");
}

// Publica el estado de un sector en formato JSON
void publishSector(const char* topic, int startIndex, int size) {
  // Verificar conexión MQTT antes de publicar
  if (!mqttClient.connected()) {
    Serial.println("[MQTT] ⚠️ No conectado, reconectando...");
    reconnect_mqtt();
  }
  
  // Crear documento JSON
  DynamicJsonDocument doc(2048);
  JsonArray array = doc.to<JsonArray>();
  
  // Añadir estados al array
  for (int i = 0; i < size; i++) {
    array.add(parkingSpots[startIndex + i]);
  }
  
  // Serializar a String
  String payload;
  serializeJson(doc, payload);
  
  // Debug
  Serial.print("[DEBUG] Payload: ");
  Serial.print(payload.length());
  Serial.println(" bytes");
  
  // Publicar con ArduinoMqttClient
  mqttClient.beginMessage(topic, payload.length(), false, 0);  // retain=false, qos=0
  mqttClient.print(payload);
  mqttClient.endMessage();
  
  Serial.print("[MQTT/TLS] ✓ Publicado ");
  Serial.print(topic);
  Serial.print(" (");
  Serial.print(payload.length());
  Serial.println(" bytes)");
}

// Publica todos los sectores
void publishAllSectors() {
  Serial.println("\n========== PUBLICANDO ESTADO ==========");
  
  publishSector(topic_sector_a, SECTOR_A_START, SECTOR_A_SIZE);
  publishSector(topic_sector_b, SECTOR_B_START, SECTOR_B_SIZE);
  publishSector(topic_sector_c, SECTOR_C_START, SECTOR_C_SIZE);
  
  // Estadísticas
  int occupied = 0;
  for (int i = 0; i < TOTAL_SPOTS; i++) {
    if (parkingSpots[i] == 1) occupied++;
  }
  
  float occupancy = (occupied * 100.0) / TOTAL_SPOTS;
  Serial.print("[Stats] Ocupación: ");
  Serial.print(occupied);
  Serial.print("/");
  Serial.print(TOTAL_SPOTS);
  Serial.print(" (");
  Serial.print(occupancy, 1);
  Serial.println("%)");
  Serial.println("========================================\n");
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("╔════════════════════════════════════════╗");
  Serial.println("║  Smart Parking Navarra - TLS Mode    ║");
  Serial.println("║      600 Plazas - 3 Sectores (A,B,C) ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Inicializar random seed
  randomSeed(analogRead(0));
  
  // WiFi
  setup_wifi();
  
  // Inicializar parking
  initializeParking();
  
  // Primera publicación
  reconnect_mqtt();
  publishAllSectors();
  
  Serial.println("[Ready] Sistema operativo con TLS\n");
}

// ========== LOOP ==========
void loop() {
  // Mantener conexión MQTT
  if (!mqttClient.connected()) {
    reconnect_mqtt();
  }
  mqttClient.poll();  // Necesario para ArduinoMqttClient
  
  // Actualizar cada X segundos
  unsigned long now = millis();
  if (now - lastUpdate >= updateInterval) {
    lastUpdate = now;
    
    // Simular cambios
    simulateChanges();
    
    // Publicar nuevo estado
    publishAllSectors();
  }
}

