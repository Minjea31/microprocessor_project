void setup() {
  Serial.begin(9600);     // 시리얼 9600bps로 시작
  while (!Serial) { }     // USB 시리얼이 연결될 때까지 대기
}

void loop() {
  Serial.println("Upload OK!");  // 매초 한 줄씩 출력
  delay(1000);
}
