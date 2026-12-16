// Détecteur de bruit connecté | Youssef Jbeniani | LCE IoT 3
// Simulation de niveaux relatifs. Aucun son réel n'est enregistré.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define MQTT_ACTIF 0
#if MQTT_ACTIF
#include <WiFi.h>
#include <mqtt_client.h>
#include <esp_idf_version.h>
#include "config_privee.h"
esp_mqtt_client_handle_t client = nullptr;
volatile bool connecte = false, resynchroniser = false;
void evenement(void *, esp_event_base_t, int32_t id, void *) {
  if (id == MQTT_EVENT_CONNECTED) { connecte = true; resynchroniser = true; }
  if (id == MQTT_EVENT_DISCONNECTED) connecte = false;
}
void demarrerReseau() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin("Wokwi-GUEST", "", 6);
  esp_mqtt_client_config_t cfg = {};
#if ESP_IDF_VERSION_MAJOR >= 5
  cfg.broker.address.uri = MQTT_URI;
  cfg.broker.verification.certificate = MQTT_CA;
  cfg.credentials.username = MQTT_USER;
  cfg.credentials.authentication.password = MQTT_PASS;
  cfg.network.reconnect_timeout_ms = 5000;
#else
  cfg.uri = MQTT_URI;
  cfg.cert_pem = MQTT_CA;
  cfg.username = MQTT_USER;
  cfg.password = MQTT_PASS;
  cfg.reconnect_timeout_ms = 5000;
#endif
  client = esp_mqtt_client_init(&cfg);
  if (client) {
    esp_mqtt_client_register_event(client, (esp_mqtt_event_id_t)ESP_EVENT_ANY_ID, evenement, nullptr);
    esp_mqtt_client_start(client);
  }
}
#endif

constexpr int LED_ROUGE = 27, MODE = 32, POT = 34;
constexpr int HAUT = 120, BAS = 80; // dixièmes de dB
const int reference[10] = {98,100,102,101,99,100,101,99,100,100};
const int exemple[14] = {2,18,3,12,14,15,13,16,11,9,7,5,6,4};
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool ecran = false, alerte = false, manuel = false;
int suite = 0, etape = 0, nbRef = 0, tri[10], courbe[14] = {};
float r0 = 0;
uint32_t prochain, seq = 0;

// Un changement d'état exige des secondes consécutives.
bool detecter(int niveau) {
  const bool condition = alerte ? niveau <= BAS : niveau >= HAUT;
  suite = condition ? suite + 1 : 0;
  if (suite < (alerte ? 3 : 5)) return false;
  alerte = !alerte;
  suite = 0;
  return true;
}

void envoyer(const char *sujet, const char *json, int qos) {
  Serial.printf("%s QoS%d %s\n", sujet, qos, json);
#if MQTT_ACTIF
  if (connecte && client)
    esp_mqtt_client_enqueue(client, sujet, json, 0, qos, 0, true);
#endif
}

void calibrer() {
  int valeur = reference[nbRef], i = nbRef;
  while (i > 0 && tri[i-1] > valeur) { tri[i] = tri[i-1]; --i; }
  tri[i] = valeur;
  ++nbRef;
  Serial.printf("Reference %d/10 | RMS simule = %d\n", nbRef, valeur);
  if (nbRef == 10) {
    r0 = (tri[4]+tri[5])/2.0f;
    Serial.printf("Mediane R0 = %.1f\n", r0);
  }
  if (!ecran) return;
  oled.clearDisplay();
  oled.setCursor(0, 1); oled.setTextSize(1); oled.print("BRUIT  /  SALLE 01");
  oled.setCursor(0, 20); oled.setTextSize(2); oled.print("REF "); oled.print(nbRef); oled.print("/10");
  oled.drawRect(0, 46, 128, 10, WHITE);
  oled.fillRect(3, 49, nbRef * 12, 4, WHITE);
  oled.display();
}

void afficher(int niveau) {
  if (!ecran) return;
  oled.clearDisplay();
  oled.setTextSize(1); oled.setCursor(0, 0);
  oled.print(manuel ? "MANUEL" : "DEMO ");
  if (!manuel) { oled.print(etape); oled.print("/14"); }
  oled.setCursor(90,0); oled.print(alerte ? "ALERTE" : "CALME");
  oled.setTextSize(2); oled.setCursor(0, 13);
  oled.print("+"); oled.print(niveau / 10.0f, 1); oled.print(" dB");
  oled.setTextSize(1); oled.setCursor(106, 20);
  oled.print(suite); oled.print(alerte ? "/3" : "/5");
  int seuil = alerte ? BAS : HAUT;
  int y = 63 - seuil/8;
  for (int x=0; x<126; x+=4) oled.drawPixel(x,y,WHITE);
  for (int i=0; i<14; ++i) {
    int h = 1 + courbe[i]/8;
    oled.fillRect(9*i+1,64-h,6,h,WHITE);
  }
  oled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_ROUGE, OUTPUT);
  digitalWrite(LED_ROUGE, LOW);
  pinMode(MODE, INPUT_PULLUP);
  analogReadResolution(12);
  Wire.begin(21,22);
  ecran = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, true, false);
  if (ecran) { oled.setTextColor(WHITE); oled.setTextWrap(false); }
#if MQTT_ACTIF
  demarrerReseau();
#else
  Serial.println("Simulation locale | Apercu MQTT uniquement");
#endif
  prochain = millis() + 1000;
}

void loop() {
  delay(5);
  if ((int32_t)(millis()-prochain) < 0) return;
  prochain += 1000;
  if (nbRef < 10) { calibrer(); return; }

  bool nouveauMode = digitalRead(MODE) == LOW;
  if (nouveauMode != manuel) {
    manuel = nouveauMode;
    suite = etape = 0;
    memset(courbe, 0, sizeof(courbe));
  }
  // Source simulée à la place des trames I2S du microphone.
  float entree = manuel ? 24.0f * analogRead(POT)/4095.0f : exemple[etape];
  if (!manuel) etape++;
  float rms = 100.0f * powf(10.0f, entree/20.0f);
  int niveau = lroundf(200.0f * log10f(rms/r0));
  bool changement = detecter(niveau);
  digitalWrite(LED_ROUGE, alerte ? HIGH : LOW);
  for (int i=0; i<13; ++i) courbe[i] = courbe[i+1];
  courbe[13] = niveau;
  afficher(niveau);
  ++seq;
  if (!manuel) Serial.printf("Demo t=%d s | ", etape);
  char json[96];
  snprintf(json, sizeof(json), "{\"seq\":%lu,\"db\":%.1f,\"alerte\":%s}",
           (unsigned long)seq, niveau/10.0f, alerte ? "true" : "false");
  envoyer("salle01/bruit", json, 0);
#if MQTT_ACTIF
  if (resynchroniser) { resynchroniser = false; changement = true; }
#endif
  if (changement) envoyer("salle01/alerte", json, 1);
  if (etape == 14) etape = 0;
}
