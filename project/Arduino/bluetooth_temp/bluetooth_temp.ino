#include <SoftwareSerial.h>
#include "DHT.h"

// 블루투스 모듈과 연결할 핀 정의
#define BT_RXD 8   // 블루투스 TX → Arduino RX (SoftwareSerial 수신)
#define BT_TXD 7   // Arduino TX → 블루투스 RX (SoftwareSerial 송신)
SoftwareSerial bluetooth(BT_RXD, BT_TXD);

// DHT 센서 핀 및 타입 정의
#define DHTPIN 2       // DHT11 데이터 핀을 Arduino 디지털 2번에 연결
#define DHTTYPE DHT11  // DHT11 센서 사용 시
DHT dht(DHTPIN, DHTTYPE);

unsigned long previousMillis = 0;      // 마지막으로 메시지를 보낸 시간 저장
const long interval      = 1000;      // 기본 주기: 1초

void setup() {
  // USB 시리얼 모니터용
  Serial.begin(9600);
  while (!Serial) { /* Leonardo/Micro 보드용 대기 */ }

  // 블루투스 통신 초기화 (HC-05/06 기본 9600bps)
  bluetooth.begin(9600);

  // DHT 센서 초기화
  dht.begin();

  Serial.println(F("=== Bluetooth + DHT11 온습도 전송 예제 ==="));
  Serial.println(F("0.5초마다 DHT11에서 읽은 온습도를 블루투스로 전송합니다."));
  Serial.println(F("-----------------------------------------------"));
}

void loop() {
  unsigned long currentMillis = millis();

  // 0.5초(500ms) 간격으로 DHT11 읽어서 블루투스로 전송
  if (currentMillis - previousMillis >= (interval / 2)) {
    previousMillis = currentMillis;

    // DHT11에서 습도와 온도 읽기
    float humidity    = dht.readHumidity();
    float temperature = dht.readTemperature();

    // 읽기 실패했을 때 체크
    if (isnan(humidity) || isnan(temperature)) {
      Serial.println(F("❌ DHT11 센서 읽기 실패"));
      // 블루투스로도 실패 메시지 전송할 수 있음 (선택)
      bluetooth.println(F("ERROR: DHT11 읽기 실패"));
    } else {
      // 소수점 첫째 자리까지 포맷팅
      String dataOut = "T:" + String(temperature, 1) + "C "
                     + "H:" + String(humidity,    1) + "%";

      // 블루투스로 데이터 전송
      bluetooth.println(dataOut);
      // USB 시리얼 모니터에도 출력
      Serial.println(dataOut);
    }
  }

  // 블루투스로부터 데이터가 들어오면 USB 시리얼 모니터에 그대로 출력
  if (bluetooth.available()) {
    String incoming = bluetooth.readStringUntil('\n');
    incoming.trim();
    Serial.print(F("[BT → RX] "));
    Serial.println(incoming);
  }

  // USB 시리얼 모니터로부터 데이터가 들어오면 블루투스로 그대로 전송
  if (Serial.available()) {
    String fromPC = Serial.readStringUntil('\n');
    fromPC.trim();
    bluetooth.print(fromPC);
    bluetooth.print('\n');
    Serial.print(F("[PC → BT] "));
    Serial.println(fromPC);
  }
}
