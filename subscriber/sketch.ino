#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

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

const char* MQTT_USER     = "wokwi_sub";
const char* MQTT_PASSWORD = "SUA_SENHA";

const char* MQTT_CLIENT_ID = "esp32-INF01-subscriber";

const char* TOPICO_TEMPERATURA = "INF01/temp";
const char* TOPICO_UMIDADE     = "INF01/umid";
const char* TOPICO_GAS         = "INF01/co2";

// =====================================================
// Display ILI9341
// =====================================================

#define TFT_CS   5
#define TFT_DC   2
#define TFT_SCK  18
#define TFT_MISO 19
#define TFT_MOSI 23

Adafruit_ILI9341 tft(TFT_CS, TFT_DC);

// =====================================================
// Objetos de rede
// =====================================================

WiFiClientSecure wifiClient;
PubSubClient mqtt(wifiClient);

// =====================================================
// Valores recebidos
// =====================================================

String temperatura = "--";
String umidade      = "--";
String estadoGas    = "--";

// =====================================================
// Cores
// =====================================================

#define COR_FUNDO       ILI9341_BLACK
#define COR_TITULO      ILI9341_CYAN
#define COR_TEMPERATURA ILI9341_YELLOW
#define COR_UMIDADE     ILI9341_GREEN
#define COR_SEGURO      ILI9341_GREEN
#define COR_ALERTA      ILI9341_RED
#define COR_LABEL       ILI9341_WHITE
#define COR_BORDA       0x4208

// =====================================================
// Atualização do display
// =====================================================

void atualizarTemperatura() {
  tft.fillRect(15, 82, 220, 40, COR_FUNDO);
  tft.setTextSize(3);
  tft.setTextColor(COR_TEMPERATURA);
  tft.setCursor(25, 88);
  tft.print(temperatura);
  tft.print(" C");
}

void atualizarUmidade() {
  tft.fillRect(15, 162, 220, 40, COR_FUNDO);
  tft.setTextSize(3);
  tft.setTextColor(COR_UMIDADE);
  tft.setCursor(25, 168);
  tft.print(umidade);
  tft.print(" %");
}

void atualizarEstadoGas() {
  tft.fillRect(15, 242, 220, 45, COR_FUNDO);
  tft.setTextSize(3);
  tft.setCursor(25, 250);

  if (estadoGas == "UNSAFE") {
    tft.setTextColor(COR_ALERTA);
  } else if (estadoGas == "SAFE") {
    tft.setTextColor(COR_SEGURO);
  } else {
    tft.setTextColor(COR_LABEL);
  }

  tft.print(estadoGas);
}

void desenharTela() {
  tft.fillScreen(COR_FUNDO);

  tft.setTextSize(2);
  tft.setTextColor(COR_TITULO);
  tft.setCursor(25, 15);
  tft.print("Qualidade do Ar");

  tft.drawFastHLine(10, 42, 220, COR_BORDA);

  tft.setTextColor(COR_LABEL);
  tft.setCursor(15, 55);
  tft.print("Temperatura:");

  tft.setCursor(15, 135);
  tft.print("Umidade:");

  tft.setCursor(15, 215);
  tft.print("Estado do gas:");

  atualizarTemperatura();
  atualizarUmidade();
  atualizarEstadoGas();
}

// =====================================================
// Callback MQTT
// =====================================================

void callback(char* topic, byte* payload, unsigned int length) {
  String mensagem;
  mensagem.reserve(length);

  for (unsigned int i = 0; i < length; i++) {
    mensagem += static_cast<char>(payload[i]);
  }

  String topicoRecebido = String(topic);

  Serial.print("Topico: ");
  Serial.print(topicoRecebido);
  Serial.print(" | Mensagem: ");
  Serial.println(mensagem);

  if (topicoRecebido == TOPICO_TEMPERATURA) {
    temperatura = mensagem;
    atualizarTemperatura();
  } else if (topicoRecebido == TOPICO_UMIDADE) {
    umidade = mensagem;
    atualizarUmidade();
  } else if (topicoRecebido == TOPICO_GAS) {
    estadoGas = mensagem;
    atualizarEstadoGas();
  }
}

// =====================================================
// Wi-Fi
// =====================================================

void conectarWiFi() {
  tft.fillScreen(COR_FUNDO);
  tft.setTextSize(2);
  tft.setTextColor(COR_TITULO);
  tft.setCursor(20, 100);
  tft.print("Conectando WiFi");

  Serial.print("Conectando ao Wi-Fi");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int pontos = 0;

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    tft.setCursor(20 + (pontos % 10) * 12, 130);
    tft.print(".");
    pontos++;
    delay(300);
  }

  Serial.println();
  Serial.println("Wi-Fi conectado!");
  Serial.print("Endereco IP: ");
  Serial.println(WiFi.localIP());

  tft.fillScreen(COR_FUNDO);
  tft.setTextColor(COR_SEGURO);
  tft.setCursor(20, 100);
  tft.print("WiFi OK!");
  delay(800);
}

// =====================================================
// MQTT
// =====================================================

void conectarBroker() {
  tft.fillScreen(COR_FUNDO);
  tft.setTextSize(2);
  tft.setTextColor(COR_TITULO);
  tft.setCursor(20, 100);
  tft.print("Conectando MQTT");

  Serial.println("Conectando ao broker MQTT...");

  while (!mqtt.connected()) {
    wifiClient.stop();

    Serial.print("Tentando conectar como ");
    Serial.println(MQTT_CLIENT_ID);

    if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("Broker MQTT conectado!");

      bool inscricaoTemperatura = mqtt.subscribe(TOPICO_TEMPERATURA);
      bool inscricaoUmidade     = mqtt.subscribe(TOPICO_UMIDADE);
      bool inscricaoGas         = mqtt.subscribe(TOPICO_GAS);

      Serial.println(
        inscricaoTemperatura
          ? "Inscrito em INF01/temp."
          : "Falha ao assinar INF01/temp."
      );

      Serial.println(
        inscricaoUmidade
          ? "Inscrito em INF01/umid."
          : "Falha ao assinar INF01/umid."
      );

      Serial.println(
        inscricaoGas
          ? "Inscrito em INF01/co2."
          : "Falha ao assinar INF01/co2."
      );

      tft.fillScreen(COR_FUNDO);
      tft.setTextColor(COR_SEGURO);
      tft.setCursor(20, 100);
      tft.print("Broker OK!");
      delay(800);
    } else {
      Serial.print("Falha MQTT. Codigo: ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

// =====================================================
// Setup
// =====================================================

void setup() {
  Serial.begin(115200);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);

  tft.begin();
  tft.setRotation(0);

  tft.fillScreen(COR_FUNDO);
  tft.setTextSize(2);
  tft.setTextColor(COR_TITULO);
  tft.setCursor(35, 100);
  tft.print("Display OK");
  delay(1000);

  // Adequado somente para a POC: a conexão é cifrada,
  // mas o certificado do servidor não é validado.
  wifiClient.setInsecure();

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(callback);
  mqtt.setKeepAlive(60);

  conectarWiFi();
  conectarBroker();
  desenharTela();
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
    desenharTela();
  }

  mqtt.loop();
}
