# 헬멧 미착용 시 킥보드 정지 (comsigi)

숭실대학교 컴퓨터시스템기초설계 1조 팀 프로젝트입니다.

## 1. 프로젝트 개요

헬멧을 쓰지 않으면 킥보드 모터가 돌지 않게 하는 시스템입니다.
헬멧 보드가 FSR(압력 센서)과 리드 스위치(버클)로 착용 여부를 판정하고, 그 결과를 BLE로 킥보드 쪽 보드에 보냅니다.

- 헬멧부: ESP32-C3 Super Mini (기존 XIAO nRF52840이 손상되어 교체)
- 킥보드부: Arduino UNO Q (BLE 수신 → 모터 제어)

## 2. 디렉토리 구조

```
comsigi/
├── firmware/
│   ├── helmet/
│   │   └── esp32c3/
│   │       └── esp32c3_helmet/
│   │           └── esp32c3_helmet.ino   # 헬멧부 펌웨어
│   └── scooter/
│       └── uno-q/                       # (비어 있음) 킥보드부 코드 자리
├── hardware/
│   ├── helmet/
│   │   ├── circuit/                     # 헬멧부 회로도
│   │   ├── pcb/                         # (비어 있음)
│   │   └── components/                  # (비어 있음)
│   ├── scooter/
│   │   ├── circuit/                     # (비어 있음)
│   │   ├── pcb/                         # (비어 있음)
│   │   └── components/                  # (비어 있음)
│   └── power/                           # (비어 있음)
├── docs/
│   ├── design/                          # 초기 설계 자료
│   ├── troubleshooting/                 # 문제 해결 기록
│   ├── development-log/                 # (비어 있음)
│   └── references/                      # (비어 있음)
├── .gitignore
└── README.md
```

빈 폴더에는 Git이 폴더를 추적하도록 `.gitkeep` 파일을 넣어 두었습니다.

## 3. 시스템 구성

```
[헬멧] FSR + 리드 스위치 → ESP32-C3 ──BLE──▶ [킥보드] Arduino UNO Q → 모터 드라이버 → 모터
```

## 4. 헬멧부 하드웨어 연결

`firmware/helmet/esp32c3/esp32c3_helmet/esp32c3_helmet.ino` 주석과 `hardware/helmet/circuit/` 회로도 기준입니다.

| 부품 | 연결 |
|---|---|
| FSR | 3V3 ─ FSR ─ GPIO3, GPIO3 ─ 분압 저항 ─ GND |
| 리드 스위치 | GPIO4 ─ 리드 스위치 ─ GND (내부 풀업 사용) |

- GPIO2·8·9는 부팅 모드 결정 핀(strapping)이라 센서에 쓰지 않습니다.
- 입력 전압은 3.3V 이하만 사용합니다.

## 5. 헬멧부 펌웨어 동작

- FSR 값은 12비트 ADC(0~4095)로 읽습니다.
- 착용 판정: `FSR 값 >= FSR_WORN_MIN` **그리고** 리드 스위치가 LOW(버클 결합)일 때 착용(1)으로 봅니다.
- `FSR_WORN_MIN`은 현재 저장소 코드 기준 `80`입니다. 헬멧 착용 실측값에 맞춰 조정해야 합니다.
- 0.1초마다 센서 값을 읽고, 시리얼(115200)에 `FSR | REED | IS_WORN | BLE` 상태를 출력합니다.

### BLE 사양

| 항목 | 값 |
|---|---|
| 기기명 | `XIAO_Helmet` (킥보드 쪽 코드 호환을 위해 기존 이름 유지) |
| Service UUID | `19B10000-E8F2-537E-4F6C-D104768A1214` |
| IS_WORN (Read/Notify) | `19B10001-E8F2-537E-4F6C-D104768A1214` · 1바이트, 값이 바뀔 때 알림 |
| SENSOR (Read/Notify) | `19B10002-E8F2-537E-4F6C-D104768A1214` · 4바이트 `[fsr 하위, fsr 상위, reed, is_worn]`, 연결 중 0.1초마다 알림 |

연결이 끊기면 다시 광고(advertising)를 시작해 재연결을 기다립니다.

## 6. 펌웨어 업로드 (헬멧부)

Arduino IDE:
1. 보드 매니저에서 `esp32` (Espressif) 설치
2. 보드: **ESP32C3 Dev Module**
3. Tools → USB CDC On Boot: **Enabled**
4. 포트 선택 후 업로드

arduino-cli:
```bash
arduino-cli compile --upload \
  --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,FlashMode=dio \
  -p <포트> firmware/helmet/esp32c3/esp32c3_helmet
```

> IDE가 보드를 다른 보드(예: ESP32-S3 계열)로 자동 인식하면 업로드가 실패합니다. 보드를 직접 ESP32C3 Dev Module로 선택하세요.
> 시리얼 모니터가 포트를 잡고 있으면 업로드가 안 되니 먼저 닫으세요.

## 7. 킥보드부 (Arduino UNO Q)

킥보드부 코드는 **아직 이 저장소에 포함되어 있지 않습니다.** 추가할 위치는 `firmware/scooter/uno-q/`입니다.

## 8. 문서 및 자료

| 파일 | 내용 |
|---|---|
| `docs/design/1조_설계도_ChatGPT.png` | 초기 개념 설계도. 현재 구현과 다릅니다(헬멧 보드가 XIAO로 되어 있고, 릴레이·36V 배터리 구성은 구현하지 않음). |
| `docs/troubleshooting/전원 공급 해결.jpeg` | 헬멧부 브레드보드 전원 공급 구성 사진 |
| `hardware/helmet/circuit/헬멧부_회로도_ESP32C3_빵판직결.png` | ESP32-C3 헬멧부 회로도 (브레드보드 직결) |

## 9. 진행 상태

| 항목 | 상태 |
|---|---|
| 헬멧부 펌웨어 (착용 판정 + BLE 전송) | 저장소에 포함 |
| 헬멧부 회로도 | 저장소에 포함 |
| 킥보드부 코드 | 저장소 미포함 |
| FSR 기준값 실측 보정 | 진행 필요 |
| 시나리오별 검증 실험 | 미완료 |

## 10. 파일 관리 규칙

- 펌웨어는 `firmware/<헬멧|킥보드>/<보드>/` 아래에 둡니다. Arduino 스케치는 폴더 이름과 `.ino` 파일 이름을 같게 맞춥니다.
- 회로도·PCB·부품 자료는 `hardware/<helmet|scooter>/` 아래 `circuit` / `pcb` / `components`로 나눕니다. 전원 관련 자료는 `hardware/power/`에 둡니다.
- 설계 자료는 `docs/design/`, 문제 해결 기록은 `docs/troubleshooting/`, 개발 일지는 `docs/development-log/`, 참고 자료(데이터시트 링크 등)는 `docs/references/`에 둡니다.
- 파일을 옮길 때는 이력이 남도록 `git mv`를 사용합니다.
- 비밀번호, API 키 같은 인증 정보는 커밋하지 않습니다(`.env`는 `.gitignore`에 포함).
