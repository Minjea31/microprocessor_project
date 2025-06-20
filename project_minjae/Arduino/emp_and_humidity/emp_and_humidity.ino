#include <DHT.h>            // Adafruit DHT 센서 라이브러리 포함

//-----------------------------
// 센서 타입 및 핀 정의
//-----------------------------
#define DHTPIN 2            // DHT11 데이터 신호 핀 (디지털 2번에 연결)
#define DHTTYPE DHT11       // 센서 타입을 DHT11으로 지정
DHT dht(DHTPIN, DHTTYPE);   // DHT 객체 생성

//-----------------------------
// 초기 설정 (setup)
//-----------------------------
void setup() {
  Serial.begin(9600);       // 시리얼 통신 시작 (9600 baud)
  while (!Serial) {         // USB 시리얼이 연결될 때까지 대기 (Leonardo/Micro 같은 보드만 필요)
    ;                       // 빈 루프
  }
  dht.begin();              // DHT 센서 구동 시작
  Serial.println(F("DHT11 온/습도 센서 예제"));
  Serial.println(F("--------------------------"));
}

//-----------------------------
// 반복 실행 (loop)
//-----------------------------
void loop() {
  delay(200);  // DHT 센서는 1~2초마다 데이터를 요청해야 안정적임

  // 습도와 온도 값을 읽어서 각각 변수에 저장
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // 읽기 실패 시 다시 시도
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("센서에서 데이터를 읽을 수 없습니다!"));
    return;
  }

  // 결과 출력 (소수점 첫째 자리까지)
  Serial.print(F("습도: "));
  Serial.print(humidity, 1);
  Serial.print(F(" %\t"));

  Serial.print(F("온도: "));
  Serial.print(temperature, 1);
  Serial.println(F(" °C"));
}
