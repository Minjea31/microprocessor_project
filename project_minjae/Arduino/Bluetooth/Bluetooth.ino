#include <SoftwareSerial.h>

// 블루투스 모듈과 연결할 핀 정의
#define BT_RXD 8   // 블루투스 TX → Arduino RX (SoftwareSerial 수신)
#define BT_TXD 7   // Arduino TX → 블루투스 RX (SoftwareSerial 송신)

// SoftwareSerial 객체 생성 (첫번째 매개변수: RX, 두번째: TX)
SoftwareSerial bluetooth(BT_RXD, BT_TXD);

unsigned long previousMillis = 0;  // 마지막으로 메시지를 보낸 시간 저장
const long interval = 1000;       // 메시지 전송 주기 (1초)

void setup() {
  Serial.begin(9600);            // USB 시리얼 모니터 통신 시작 (PC와의 통신)
  while (!Serial) { /* Leonardo/Micro 용 대기 */ }

  bluetooth.begin(9600);         // 블루투스 모듈과 9600bps로 통신 시작
  Serial.println("=== Bluetooth 모듈 테스트 ===");
  Serial.println("모듈에 전원이 공급되면 1초마다 'Ping'을 전송합니다.");
  Serial.println("휴대폰/PC 블루투스 터미널로 페어링 후 확인하세요.");
  Serial.println("-----------------------------------");
}

void loop() {
  unsigned long currentMillis = millis();

  // 1초 간격으로 블루투스 모듈에 "13241234" 메시지 전송
  if (currentMillis - previousMillis >= interval/2) {
    previousMillis = currentMillis;
    // 블루투스로 "Ping" 전송
    bluetooth.println("12341234");
    // 시리얼 모니터에도 출력
    Serial.println("1234");
  }

  // 블루투스로부터 데이터가 들어오면 시리얼 모니터에 출력
  if (bluetooth.available()) {
    String incoming = bluetooth.readStringUntil('\n'); 
    // '\n'까지 읽어서 문자열로 만듦
    incoming.trim(); // 앞뒤 공백 제거
    Serial.print("[BT → RX] ");
    Serial.println(incoming);
  }

  // 시리얼 모니터(USB)로부터 데이터가 들어오면 블루투스로 그대로 전송
  if (Serial.available()) {
    String fromPC = Serial.readStringUntil('\n');
    fromPC.trim();
    bluetooth.print(fromPC);
    bluetooth.print('\n'); 
    Serial.print("[PC → BT] ");
    Serial.println(fromPC);
  }
}
