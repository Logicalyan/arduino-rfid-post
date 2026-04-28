#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 5
#define RST_PIN 22

MFRC522 rfid(SS_PIN, RST_PIN);

// WiFi
const char *ssid = "Rumah Biru";
const char *password = "CR273DTM";

// API Laravel (HTTPS)
const char *serverName = "http://192.168.1.9:8000/api/rfid/scan";

void setup()
{
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Init RFID
  SPI.begin();
  rfid.PCD_Init();

  Serial.println("------------------------------------------");
  Serial.println("Scan kartu/tag Anda...");
  Serial.println("------------------------------------------");
}

void loop()
{
  // Tidak ada kartu
  if (!rfid.PICC_IsNewCardPresent())
    return;

  // Tidak bisa baca UID
  if (!rfid.PICC_ReadCardSerial())
    return;

  // Ambil UID
  String uidString = "";
  for (byte i = 0; i < rfid.uid.size; i++)
  {
    if (rfid.uid.uidByte[i] < 0x10)
      uidString += "0";

    uidString += String(rfid.uid.uidByte[i], HEX);
  }

  uidString.toUpperCase();

  Serial.print("UID ditemukan: ");
  Serial.println(uidString);

  HTTPClient http;

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("Mengirim ke server...");

    http.begin(serverName);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String httpRequestData = "uid=" + uidString;

    int httpResponseCode = http.POST(httpRequestData);

    Serial.print("HTTP Response Code: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0)
    {
      String response = http.getString();
      Serial.println("Response Body:");
      Serial.println(response);
    }
    else
    {
      Serial.print("Request Error: ");
      Serial.println(http.errorToString(httpResponseCode));
    }

    http.end();
  }
  else
  {
    Serial.println("WiFi Disconnect!");
  }

  Serial.println("------------------------------------------");

  // Stop reading
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(2000);
}