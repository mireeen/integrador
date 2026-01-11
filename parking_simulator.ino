/*
 * Smart Parking System - ESP32 Simulator
 * 
 * Simula 626 plazas de parking divididas en 4 sectores:
 * - Sector A: 200 plazas (índices 0-199)
 * - Sector B: 200 plazas (índices 200-399)
 * - Sector C: 200 plazas (índices 400-599)
 * - Sector S: 26 plazas (índices 600-625) - Especiales (EV + Movilidad Reducida)
 * 
 * Broker MQTT: broker.hivemq.com (público)
 * Topics: navarra/parking/sector/{A|B|C|S}
 * Payload: JSON array de estados [1,0,1,0,...] donde 1=ocupado, 0=libre
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ========== CONFIGURACIÓN WIFI ==========
const char* ssid = "TU_WIFI_SSID";        // ⚠️ CAMBIAR POR TU RED
const char* password = "TU_WIFI_PASSWORD"; // ⚠️ CAMBIAR POR TU CONTRASEÑA

// ========== CONFIGURACIÓN MQTT ==========
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_client_id = "ESP32_ParkingNavarra_001"; // ID único

// ========== TOPICS MQTT ==========
const char* topic_sector_a = "navarra/parking/sector/A";
const char* topic_sector_b = "navarra/parking/sector/B";
const char* topic_sector_c = "navarra/parking/sector/C";
const char* topic_sector_s = "navarra/parking/sector/S";

// ========== ESTRUCTURA DE DATOS ==========
#define TOTAL_SPOTS 626
#define SECTOR_A_SIZE 200
#define SECTOR_B_SIZE 200
#define SECTOR_C_SIZE 200
#define SECTOR_S_SIZE 26

// Array global: 0=libre, 1=ocupado
byte parkingSpots[TOTAL_SPOTS];

// Índices de inicio de cada sector
#define SECTOR_A_START 0
#define SECTOR_B_START 200
#define SECTOR_C_START 400
#define SECTOR_S_START 600

// ========== CLIENTES ==========
WiFiClient espClient;
PubSubClient client(espClient);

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
  while (!client.connected()) {
    Serial.print("[MQTT] Conectando a broker...");
    
    if (client.connect(mqtt_client_id)) {
      Serial.println(" ✓ Conectado");
    } else {
      Serial.print(" ✗ Error, rc=");
      Serial.print(client.state());
      Serial.println(" Reintentando en 5s...");
      delay(5000);
    }
  }
}

// Inicializa el parking con valores aleatorios
void initializeParking() {
  Serial.println("[Init] Inicializando 626 plazas...");
  
  for (int i = 0; i < TOTAL_SPOTS; i++) {
    // 60% probabilidad de estar ocupado al inicio
    parkingSpots[i] = (random(100) < 60) ? 1 : 0;
  }
  
  Serial.println("[Init] ✓ Parking inicializado");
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
  // Crear documento JSON
  DynamicJsonDocument doc(2048); // Buffer suficiente para ~200 valores
  JsonArray array = doc.to<JsonArray>();
  
  // Añadir estados al array
  for (int i = 0; i < size; i++) {
    array.add(parkingSpots[startIndex + i]);
  }
  
  // Serializar a String
  String payload;
  serializeJson(doc, payload);
  
  // Publicar
  if (client.publish(topic, payload.c_str())) {
    Serial.print("[MQTT] ✓ Publicado ");
    Serial.print(topic);
    Serial.print(" (");
    Serial.print(payload.length());
    Serial.println(" bytes)");
  } else {
    Serial.print("[MQTT] ✗ Error publicando ");
    Serial.println(topic);
  }
}

// Publica todos los sectores
void publishAllSectors() {
  Serial.println("\n========== PUBLICANDO ESTADO ==========");
  
  publishSector(topic_sector_a, SECTOR_A_START, SECTOR_A_SIZE);
  publishSector(topic_sector_b, SECTOR_B_START, SECTOR_B_SIZE);
  publishSector(topic_sector_c, SECTOR_C_START, SECTOR_C_SIZE);
  publishSector(topic_sector_s, SECTOR_S_START, SECTOR_S_SIZE);
  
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
  
  Serial.println("\n\n╔════════════════════════════════════════╗");
  Serial.println("║  Smart Parking Navarra - Simulador   ║");
  Serial.println("║         626 Plazas - 4 Sectores       ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Inicializar random seed
  randomSeed(analogRead(0));
  
  // WiFi
  setup_wifi();
  
  // MQTT
  client.setServer(mqtt_server, mqtt_port);
  
  // Inicializar parking
  initializeParking();
  
  // Primera publicación
  reconnect_mqtt();
  publishAllSectors();
  
  Serial.println("[Ready] Sistema operativo\n");
}

// ========== LOOP ==========
void loop() {
  // Mantener conexión MQTT
  if (!client.connected()) {
    reconnect_mqtt();
  }
  client.loop();
  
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
