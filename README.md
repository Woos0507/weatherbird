# WeatherBird

현재 시연은 **ESP32 네트워크 없는 한글 4화면 순환 버전**입니다.
시계 → 맑음 → 비 → 구름을 7초씩 표시하며, 시계는 10:21 고정 예시입니다.
`outputs/메이커톤/WeatherBird_Offline_C3/WeatherBird_Offline_C3.ino`를 업로드하세요.
[오프라인 실행 안내](outputs/메이커톤/WeatherBird_Offline_C3/README.md)


ESP32-C3 Super Mini 하나로 작동하는 날씨 알림 장치입니다.

- 1.8인치 128×160 ST7735S TFT
- 서보 2개: 기본 위치 기준 ±15도 날개짓
- 원형 네오픽셀: 날씨별 색상
- 기상청 초단기예보 / 에어코리아 미세먼지
- C3 내부 웹 대시보드와 설정 저장

**[설치·배선·실행 안내](outputs/메이커톤/README.md)**

통합 코드: `outputs/메이커톤/WeatherBird_C3/WeatherBird_C3.ino`

부품별 테스트: `outputs/메이커톤/01_Servo_C3` ~ `05_API_C3`

Arduino IDE에서 통합 `.ino`를 열면 같은 폴더의 헤더도 함께 사용합니다.
자격 정보는 장치 웹 설정에 입력하며 GitHub에 올리지 않습니다.
