void setup() {
  Serial.begin(9600);
  while (!Serial) { }      // USB 연결 후 시리얼이 열릴 때까지 대기
}

void loop() {
  Serial.println("Upload OK!");
  delay(1000);
}
