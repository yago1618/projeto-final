/*
  Trem Automático - ESP32 + Firebase Realtime Database
  Sensores: Parada 1 GPIO 25 | Parada 2 GPIO 27
  Instale a biblioteca "Firebase ESP Client" (Mobizt) pela Library Manager.
  Preencha Wi-Fi e usuário/senha do Firebase antes de gravar.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <time.h>

#define WIFI_SSID       "SEU_WIFI"
#define WIFI_PASSWORD   "SUA_SENHA_WIFI"
#define API_KEY         "SUA_FIREBASE_WEB_API_KEY"
#define DATABASE_URL    "https://senai-23-10-2026-default-rtdb.firebaseio.com/"
#define USER_EMAIL      "USUARIO_FIREBASE"
#define USER_PASSWORD   "SENHA_USUARIO_FIREBASE"

const int SENSOR1 = 25;
const int SENSOR2 = 27;
// false = PNP ativo em HIGH; true = NPN ativo em LOW
const bool SENSOR_NPN = false;

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool ultimo1 = false;
bool ultimo2 = false;
bool primeiroEnvio = true;

bool detectado(int pino) {
  int leitura = digitalRead(pino);
  return SENSOR_NPN ? (leitura == LOW) : (leitura == HIGH);
}

bool enviarEstado(const char* caminho, bool valor, const char* caminhoTempo) {
  if (!Firebase.ready()) return false;
  bool ok = Firebase.RTDB.setBool(&fbdo, caminho, valor);
  if (!ok) {
    Serial.printf("Erro ao gravar %s: %s\n", caminho, fbdo.errorReason().c_str());
    return false;
  }
  time_t agora = time(nullptr);
  if (agora > 100000) {
    Firebase.RTDB.setDouble(&fbdo, caminhoTempo, (double)agora * 1000.0);
  }
  return true;
}

void publicarSensores(bool s1, bool s2) {
  enviarEstado("/sensores/parada1/detectado", s1, "/sensores/parada1/atualizadoEm");
  enviarEstado("/sensores/parada2/detectado", s2, "/sensores/parada2/atualizadoEm");
}

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR1, SENSOR_NPN ? INPUT_PULLUP : INPUT);
  pinMode(SENSOR2, SENSOR_NPN ? INPUT_PULLUP : INPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado.");

  configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  ultimo1 = detectado(SENSOR1);
  ultimo2 = detectado(SENSOR2);
  Serial.println("Monitoramento iniciado.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    return;
  }

  bool s1 = detectado(SENSOR1);
  bool s2 = detectado(SENSOR2);

  bool mudou1 = s1 != ultimo1;
  bool mudou2 = s2 != ultimo2;

  if (primeiroEnvio || mudou1 || mudou2) {
    if (Firebase.ready()) {
      publicarSensores(s1, s2);
      primeiroEnvio = false;
      ultimo1 = s1;
      ultimo2 = s2;
    }
  }

  if (mudou1) Serial.println(s1 ? "Parada 1: DETECTADO" : "Parada 1: livre");
  if (mudou2) Serial.println(s2 ? "Parada 2: DETECTADO" : "Parada 2: livre");

  delay(50);
}
