#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>

// Configuración cámara ESP32-CAM
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

// Configuración I2C
#define ARDUINO_I2C_ADDR 0x08
#define I2C_SDA 2
#define I2C_SCL 15

// WiFi
// const char* ssid = "Flia. Polo";
// const char* password = "0R3TL45W";

const char* ssid = "Tower Animetx";
const char* password = "12345678s";

// Dos servidores en puertos diferentes
WebServer commandServer(80);  // Comandos en puerto 80
WebServer streamServer(81);   // Stream en puerto 81

// Enviar comando I2C al Arduino
void sendI2CCommand(char command, int speed) {
  String moving = String(command) + "-" + String(speed);
  Serial.print(moving);
  Wire.beginTransmission(8);
  char buf[20];
  moving.toCharArray(buf, 20);

  Wire.write((uint8_t*)buf, strlen(buf));
  Wire.endTransmission();
}

// Endpoints para comandos - en puerto 80
void handleForward() {
  int speed = commandServer.arg("speed").toInt();
  sendI2CCommand('F', speed);
  commandServer.sendHeader("Access-Control-Allow-Origin", "*");
  commandServer.send(200, "text/plain", "Adelante con velocidad " + String(speed));
}

void handleBackward() {
  int speed = commandServer.arg("speed").toInt();
  sendI2CCommand('B', speed);
  commandServer.sendHeader("Access-Control-Allow-Origin", "*");
  commandServer.send(200, "text/plain", "Atras con velocidad " + String(speed));
}

void handleLeft() {
  int speed = commandServer.arg("speed").toInt();
  sendI2CCommand('L', speed);
  commandServer.sendHeader("Access-Control-Allow-Origin", "*");
  commandServer.send(200, "text/plain", "Izquierda con velocidad " + String(speed));
}

void handleRight() {

  int speed = commandServer.arg("speed").toInt();
  sendI2CCommand('R', speed);
  commandServer.sendHeader("Access-Control-Allow-Origin", "*");
  commandServer.send(200, "text/plain", "Derecha con velocidad " + String(speed));
}

void handleStop() {
  int speed = commandServer.arg("speed").toInt();
  sendI2CCommand('S', speed);
  commandServer.sendHeader("Access-Control-Allow-Origin", "*");
  commandServer.send(200, "text/plain", "Stop");
}

// Stream de video - en puerto 81 (NO BLOQUEANTE)
void handleStream() {
  WiFiClient client = streamServer.client();

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: multipart/x-mixed-replace; boundary=frame");
  client.println("Access-Control-Allow-Origin: *");
  client.println();

  unsigned long lastFrame = millis();

  while (client.connected()) {
    // Procesar comandos periódicamente
    if (millis() - lastFrame > 50) {  // ~20 FPS
      camera_fb_t* fb = esp_camera_fb_get();
      if (!fb) {
        Serial.println("Camera capture failed");
        break;
      }

      client.println("--frame");
      client.println("Content-Type: image/jpeg");
      client.println("Content-Length: " + String(fb->len));
      client.println();
      client.write(fb->buf, fb->len);
      client.println();

      esp_camera_fb_return(fb);
      lastFrame = millis();
    }

    // Permitir que el ESP32 procese otros tasks
    delay(10);

    // Chequear si hay comandos pendientes
    commandServer.handleClient();
  }
}

void setupCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
}

void setup() {
  Serial.begin(115200);

  // Iniciar I2C
  Wire.begin(I2C_SDA, I2C_SCL);

  // Configurar cámara
  setupCamera();

  // Conectar WiFi
  WiFi.begin(ssid, password);
  Serial.print("Conectando WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi conectado");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Configurar servidor de comandos (puerto 80)
  commandServer.on("/forward", HTTP_GET, handleForward);
  commandServer.on("/backward", HTTP_GET, handleBackward);
  commandServer.on("/left", HTTP_GET, handleLeft);
  commandServer.on("/right", HTTP_GET, handleRight);
  commandServer.on("/stop", HTTP_GET, handleStop);
  commandServer.begin();
  Serial.println("Servidor de comandos en puerto 80");

  // Configurar servidor de stream (puerto 81)
  streamServer.on("/stream", HTTP_GET, handleStream);
  streamServer.begin();
  Serial.println("Servidor de stream en puerto 81");

  Serial.println("Sistema listo - Comandos:80, Stream:81");
}

void loop() {
  commandServer.handleClient();
  streamServer.handleClient();
}