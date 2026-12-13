#include <WiFi.h>
#include <mbedtls/md.h>

// Replace with your Wi-Fi credentials and shared secret before flashing
const char* ssid       = "YOUR_WIFI_SSID";
const char* password   = "YOUR_WIFI_PASSWORD";
const char* SECRET_KEY = "CHANGE_ME_SECRET_KEY";  // Must match PC

WiFiServer server(80);

// --- HMAC-SHA256 ---
String computeHMAC(const String& message) {
  byte result[32];
  mbedtls_md_context_t ctx;
  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);

  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, info, 1);
  mbedtls_md_hmac_starts(&ctx, (const byte*)SECRET_KEY, strlen(SECRET_KEY));
  mbedtls_md_hmac_update(&ctx, (const byte*)message.c_str(), message.length());
  mbedtls_md_hmac_finish(&ctx, result);
  mbedtls_md_free(&ctx);

  String hex = "";
  for (int i = 0; i < 32; i++) {
    if (result[i] < 0x10) hex += "0";
    hex += String(result[i], HEX);
  }
  return hex;
}

// --- Constant-time comparison to avoid timing side-channel leaks ---
bool constantTimeEquals(const String& a, const String& b) {
  if (a.length() != b.length()) return false;
  uint8_t diff = 0;
  for (size_t i = 0; i < a.length(); i++) {
    diff |= (uint8_t)a[i] ^ (uint8_t)b[i];
  }
  return diff == 0;
}

// --- Parse a field from raw JSON (simple, no library needed) ---
String parseJSON(const String& body, const String& key) {
  String search = "\"" + key + "\": \"";
  int start = body.indexOf(search);
  if (start == -1) {
    search = "\"" + key + "\":\"";
    start = body.indexOf(search);
  }
  if (start == -1) return "";
  start += search.length();
  int end = body.indexOf("\"", start);
  if (end == -1) return "";
  return body.substring(start, end);
}

void sendResponse(WiFiClient& client, int code, const String& msg) {
  String status = (code == 200) ? "200 OK" : "403 Forbidden";
  client.println("HTTP/1.1 " + status);
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.println(msg);
}

// Static IP address block
IPAddress local_IP(192, 168, 137, 212);
IPAddress subnet(255, 255, 255, 0);
IPAddress gateway(192, 168, 137, 1);

void setup() {
  Serial.begin(115200);

  if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("Static IP configuration failed, falling back to DHCP");
  }

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("Client connected");

  String request = "";
  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      request += c;
      if (request.endsWith("\r\n\r\n")) break;
    }
  }

  int contentLength = 0;
  int clIdx = request.indexOf("Content-Length: ");
  if (clIdx != -1) {
    contentLength = request.substring(clIdx + 16, request.indexOf("\r\n", clIdx)).toInt();
  }

  String body = "";
  while ((int)body.length() < contentLength && client.connected()) {
    if (client.available()) body += (char)client.read();
  }

  Serial.println("Body: " + body);

  String message      = parseJSON(body, "message");
  String receivedHMAC = parseJSON(body, "hmac");

  if (message == "" || receivedHMAC == "") {
    sendResponse(client, 403, "Invalid");
    client.stop();
    return;
  }

  String expectedHMAC = computeHMAC(message);
  expectedHMAC.toLowerCase();
  receivedHMAC.toLowerCase();

  Serial.println("Expected: " + expectedHMAC);
  Serial.println("Received: " + receivedHMAC);

  if (constantTimeEquals(receivedHMAC, expectedHMAC)) {
    String magic = "Valid. Was the message :D " + message + "\nI was right wasn't i  XD";
    Serial.println("[✓] HMAC Valid");
    sendResponse(client, 200, magic);
  } else {
    Serial.println("[✗] HMAC Invalid");
    String magic = "Invalid. i knew you was lying >:( ";
    sendResponse(client, 403, magic);
  }

  client.stop();
  Serial.println("Client disconnected");
}
