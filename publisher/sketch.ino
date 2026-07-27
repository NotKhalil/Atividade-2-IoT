#include <DHTesp.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// =====================================================
// Wi-Fi
// =====================================================

const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// =====================================================
// MQTT
// =====================================================

const char* MQTT_BROKER =
  "8f7acae3045d46cea6b208c3e6c29ff1.s1.eu.hivemq.cloud";

const int MQTT_PORT = 8883;

const char* MQTT_USER     = "wokwi_pub";
const char* MQTT_PASSWORD = "SUA_SENHA";

const char* MQTT_CLIENT_ID = "esp32-INF01-publisher";

const char* TOPICO_TEMPERATURA = "INF01/temp";
const char* TOPICO_UMIDADE     = "INF01/umid";
const char* TOPICO_GAS         = "INF01/co2";

// =====================================================
// Pinos
// =====================================================

const int DHT_PIN         = 18;
const int GAS_DIGITAL_PIN = 27;

// =====================================================
// Intervalo de publicação
// =====================================================

const unsigned long INTERVALO_PUBLICACAO = 5000;

unsigned long ultimaPublicacao = 0;
bool primeiraPublicacao = true;

// =====================================================
// Objetos
// =====================================================

DHTesp dhtSensor;
WiFiClientSecure wifiClient;
PubSubClient mqtt(wifiClient);

// =====================================================
// Wi-Fi
// =====================================================

void conectarWiFi() {
  Serial.println("Iniciando conexão Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("Wi-Fi conectado!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

// =====================================================
// MQTT
// =====================================================

void conectarBroker() {
  Serial.println("Iniciando conexão com o broker MQTT...");

  while (!mqtt.connected()) {
    wifiClient.stop();

    Serial.print("Tentando conectar como ");
    Serial.println(MQTT_CLIENT_ID);

    if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("Broker MQTT conectado!");
    } else {
      Serial.print("Falha MQTT. Código: ");
      Serial.println(mqtt.state());
      delay(3000);
    }
  }
}

// =====================================================
// Publicação
// =====================================================

void publicarDados() {
  TempAndHumidity dados = dhtSensor.getTempAndHumidity();

  if (isnan(dados.temperature) || isnan(dados.humidity)) {
    Serial.println("Falha ao ler o DHT22.");
    return;
  }

  int leituraDigitalGas = digitalRead(GAS_DIGITAL_PIN);

  String temperatura = String(dados.temperature, 1);
  String umidade     = String(dados.humidity, 1);

  // O DOUT é ativo em nível baixo:
  // LOW  = limiar ultrapassado
  // HIGH = abaixo do limiar
  const char* estadoGas =
    leituraDigitalGas == LOW ? "UNSAFE" : "SAFE";

  // PubSubClient publica com QoS 0. As mensagens não são retidas.
  bool temperaturaPublicada = mqtt.publish(
    TOPICO_TEMPERATURA,
    temperatura.c_str()
  );

  bool umidadePublicada = mqtt.publish(
    TOPICO_UMIDADE,
    umidade.c_str()
  );

  bool gasPublicado = mqtt.publish(
    TOPICO_GAS,
    estadoGas
  );

  Serial.println("--- Publicação MQTT ---");

  Serial.println(
    temperaturaPublicada
      ? "Temperatura publicada: " + temperatura + " °C"
      : "Falha ao publicar temperatura."
  );

  Serial.println(
    umidadePublicada
      ? "Umidade publicada: " + umidade + " %"
      : "Falha ao publicar umidade."
  );

  Serial.println(
    gasPublicado
      ? "Estado do gás publicado: " + String(estadoGas)
      : "Falha ao publicar estado do gás."
  );

  Serial.println("-----------------------");
}

// =====================================================
// Setup
// =====================================================

void setup() {
  Serial.begin(115200);

  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);
  pinMode(GAS_DIGITAL_PIN, INPUT);

  // Adequado somente para a POC: a conexão é cifrada,
  // mas o certificado do servidor não é validado.
  wifiClient.setInsecure();

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setKeepAlive(60);

  conectarWiFi();
  conectarBroker();
}

// =====================================================
// Loop
// =====================================================

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (!mqtt.connected()) {
    conectarBroker();
  }

  mqtt.loop();

  unsigned long agora = millis();
  bool intervaloAtingido =
    agora - ultimaPublicacao >= INTERVALO_PUBLICACAO;

  if (primeiraPublicacao || intervaloAtingido) {
    primeiraPublicacao = false;
    ultimaPublicacao = agora;
    publicarDados();
  }
}
