#include "DHT.h"

#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("센서에서 데이터를 읽을 수 없습니다!");
  } else {
    Serial.print("습도: ");
    Serial.print(humidity, 1);
    Serial.print("%  /  온도: ");
    Serial.print(temperature, 1);
    Serial.println(" °C");
  }

  delay(1500);
}
