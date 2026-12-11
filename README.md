# Motion Desk · 스마트 모션 데스크

이 프로젝트는 마이크로프로세서 기반의 스마트 책상 시스템입니다. 사용자 편의성과 집중력 향상을 위한 다양한 기능이 통합되어 있습니다.

---

## 📦 프로젝트 구성

### 1. **높이 조절 기능**
- **구성요소**: Stepper Motor, ULN2003, 초음파 센서(HC-SR04), 4개 버튼(Up, Down, Save, Go)
- **기능**: 책상 높이 측정 및 조절, 사용자 설정값 저장 및 호출

### 2. **스탠드 조명 제어 & 자동 조절**
- **모드 전환 버튼**으로 수동/자동 모드 선택
- **수동 모드**: 가변 저항으로 밝기 조절
- **자동 모드**: 조도 센서를 이용해 주변 밝기 감지 후 LED 자동 조절

### 3. **졸음 방지 시스템**
- **카메라(OpenCV)**를 통한 얼굴/눈 감지
- **2초 이상 눈 감김 시** 졸음으로 판단, 부저 경고음 발생
- 감지 결과는 **UART 시리얼 통신**으로 전송

### 4. **타이머 & 집중 모드**
- 버튼으로 집중 시작/중지
- **LCD에 실시간 누적 집중 시간 표시**
- 날짜가 바뀌면 **로그 파일 저장 및 초기화**  
- → `time.log`에 `YYMMDD 누적 HHMMSS` 포맷으로 기록됨

### 5. **환경 모니터링**
- **DHT11 센서**로 온도/습도 측정
- **Bluetooth 모듈**로 온습도 정보를 앱/MFC로 전송
- **온도 25℃ 이상 시 팬 자동 가동**

### 6. **원격 제어/모니터링**
- 스마트폰 앱 또는 MFC로 상태 확인 및 제어 가능

### 7. **사용자 부재 시 절전 모드**
- 얼굴 미감지 시 **LCD 및 LED, 팬 OFF**

---

## 소스와 설계 자료

| 경로 | 역할 |
| --- | --- |
| [통합 제어 프로그램](project_minjae/final_project/main/main.c) | 높이 제어, LCD, 집중 시간 등 시스템 제어 |
| [모터와 초음파](project_minjae/final_project/motor_ultra/) | 거리 측정과 모터 구동 |
| [LCD 출력](project_minjae/final_project/lcd/), [시간 기록](project_minjae/final_project/common/util_time.c) | 표시 및 집중 시간 저장 |
| [팬 제어](project_minjae/final_project/fan_ctrl/) | 환경 값에 따른 팬 PWM 제어 |
| [Arduino 스케치](project_minjae/Arduino/) | 온습도 센서·시리얼·Bluetooth 실험 |
| [카메라 기반 졸음 감지](project_yeonsu/sleep_detecion.cpp) | 눈 상태 감지와 UART 연동 |

[설계 기록 PDF](마이크로프로세서_프로젝트_노션%20페이지.pdf)에 시스템 구성과 구현 기록을 정리했습니다.

---

## 📷 시스템 예시

- LCD에 날짜 및 집중 시간 실시간 출력
- UART로 눈 감김(`'1'`) or 눈 감지(`'0'`) 신호 수신 후 LCD 백라이트 on/off 제어
- 시간 종료 시 자동 로그 기록
- 환경 변화에 따른 팬 동작, 부저 경고 등 자동 반응

---

## ⚙️ 개발 환경

- Board: Topst D3
- Language: C, C++
- Library: OpenCV (졸음 감지용), WiringPi / sysfs (GPIO 제어), I2C
- 통신: UART, Bluetooth

---

## 🧑‍💻 기여자

김민재: 집중 모드, 높이 조절, 통신 설계

연수: 조명 제어, 졸음 감지, 절전 모드
