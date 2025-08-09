#include <ESP8266WiFi.h>

const char* ssid = "LightControl";
const char* password = "12345678";
WiFiServer server(80);

#define ROOM_LIGHT D1
#define OUTDOOR_LIGHT D2

void setup() {
  Serial.begin(115200);
  delay(200);

  ESP.eraseConfig();
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPdisconnect(true);
  WiFi.disconnect();
  delay(50);

  WiFi.softAPConfig(
    IPAddress(192,168,4,1),
    IPAddress(192,168,4,1),
    IPAddress(255,255,255,0)
  );
  WiFi.softAP(ssid, password, /*channel=*/1);

  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  Serial.println("Access Point Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  pinMode(ROOM_LIGHT, OUTPUT);
  pinMode(OUTDOOR_LIGHT, OUTPUT);
  digitalWrite(ROOM_LIGHT, LOW);
  digitalWrite(OUTDOOR_LIGHT, LOW);

  server.begin();
}

void loop() {
  if (WiFi.softAPIP() == IPAddress(0,0,0,0)) {
    Serial.println("AP down — restarting");
    ESP.restart();
  }

  WiFiClient client = server.available();
  if (!client) {
    yield();
    return;
  }

  Serial.println("Client connected");
  unsigned long start = millis();
  while (!client.available()) {
    if (millis() - start > 2000) {
      Serial.println("Client timeout");
      client.stop();
      yield();
      return;
    }
    delay(1);
    yield();
  }

  // Read the request line
  String requestLine = client.readStringUntil('\r');
  client.readStringUntil('\n'); // consume \n
  Serial.println("Request: " + requestLine);

  // Read headers until blank line
  while (client.connected()) {
    String headerLine = client.readStringUntil('\r');
    client.readStringUntil('\n');
    if (headerLine.length() == 0) break;
  }

  client.flush();

  // Control logic
  if (requestLine.indexOf("GET /room/on") != -1) digitalWrite(ROOM_LIGHT, HIGH);
  else if (requestLine.indexOf("GET /room/off") != -1) digitalWrite(ROOM_LIGHT, LOW);

  if (requestLine.indexOf("GET /outdoor/on") != -1) digitalWrite(OUTDOOR_LIGHT, HIGH);
  else if (requestLine.indexOf("GET /outdoor/off") != -1) digitalWrite(OUTDOOR_LIGHT, LOW);

  String roomStatus = digitalRead(ROOM_LIGHT) ? "ON" : "OFF";
  String outdoorStatus = digitalRead(OUTDOOR_LIGHT) ? "ON" : "OFF";

  String html =
    "<!DOCTYPE html><html><head><title>Light Controller</title>"
    "<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<meta http-equiv='refresh' content='5'><style>"
    "body{font-family:sans-serif;text-align:center;padding:20px;}"
    "h2{color:#333;}button{padding:15px 30px;font-size:18px;margin:10px;width:80%;max-width:300px;}"
    "</style></head><body>"
    "<h2>Room Light - " + roomStatus + "</h2>"
    "<a href='/room/on'><button>&#128161; ON</button></a><br>"
    "<a href='/room/off'><button>&#10060; OFF</button></a><br><br>"
    "<h2>Outdoor Light - " + outdoorStatus + "</h2>"
    "<a href='/outdoor/on'><button>&#127774; ON</button></a><br>"
    "<a href='/outdoor/off'><button>&#127761; OFF</button></a><br><br>"
    "<p>Auto‑refreshing every 5 seconds ⏱️</p>"
    "</body></html>";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();
  client.print(html);

  delay(10);
  client.stop();
  Serial.println("Client disconnected");
  yield();
}



