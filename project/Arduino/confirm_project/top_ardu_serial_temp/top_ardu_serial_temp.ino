#include <SoftwareSerial.h>
#include <DHT.h>

// 블루투스 모듈 핀 설정
#define BT_RXD 8
#define BT_TXD 7
SoftwareSerial bluetooth(BT_RXD, BT_TXD);

// DHT 센서 핀 및 타입 설정
#define DHTPIN 2         // DHT 센서 데이터 핀
#define DHTTYPE DHT11    // 또는 DHT22
DHT dht(DHTPIN, DHTTYPE);

unsigned long previousMillis = 0;
const long interval = 1000;  // 2초마다 전송

void setup() {
  Serial.begin(9600);
  bluetooth.begin(9600);
  dht.begin();

  Serial.println("=== Bluetooth 온습도 전송 시작 ===");
  bluetooth.println("Bluetooth 연결됨. 온습도 전송 시작");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    float temp = dht.readTemperature();  // 섭씨 온도
    float humi = dht.readHumidity();     // 습도

    // 센서 오류 처리
    if (isnan(temp) || isnan(humi)) {
      Serial.println("DHT 센서 오류!");
      return;
    }

    // 문자열로 구성: "T:24.00,H:52.00"
    String data = "T: " + String(temp, 1) + ", H: " + String(humi, 1);

    // 시리얼 및 블루투스로 전송
    Serial.println(data);
    bluetooth.println(data);
  }

  // 블루투스로 받은 데이터 처리
  if (bluetooth.available()) {
    String incoming = bluetooth.readStringUntil('\n');
    incoming.trim();
    Serial.print("[BT → RX] ");
    Serial.println(incoming);
  }

  // PC에서 보낸 데이터 → 블루투스로 전송
  if (Serial.available()) {
    String fromPC = Serial.readStringUntil('\n');
    fromPC.trim();
    bluetooth.println(fromPC);
    Serial.print("[PC → BT] ");
    Serial.println(fromPC);
  }
}
