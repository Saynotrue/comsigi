#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ESP32-C3 헬멧부 (XIAO nRF52840 소손 후 교체)
// 배선 (빵판, 센서는 헬멧에서 연장선으로 연결):
//   FSR  : 3V3 ── FSR ──┬── GPIO3
//                       └── 분압 저항 ── GND
//   리드 : GPIO4 ── 리드 스위치 ── GND
// GPIO2·8·9는 부팅 모드 결정 핀(strapping)이라 센서에 쓰지 않음. 입력 전압은 3.3V 이하만.
const int FSR_PIN = 3;       // 압력 센서 (FSR), ADC1
const int REED_PIN = 4;      // 버클 (리드 스위치)

// 착용 판정 FSR 기준값 (ESP32-C3 ADC는 12비트 0~4095 → 기존 10비트 기준 20 × 4)
// (헬멧 착용 실측값에 맞춰 조정)
const int FSR_WORN_MIN = 80;

// BLE 기기명·UUID는 기존과 동일하게 유지 (UNO Q 쪽 ble_host.py 수정 불필요)
#define DEVICE_NAME  "XIAO_Helmet"
#define SERVICE_UUID "19B10000-E8F2-537E-4F6C-D104768A1214"
#define IS_WORN_UUID "19B10001-E8F2-537E-4F6C-D104768A1214"
// CSV 로그용 센서 원본값: [fsr 하위바이트, fsr 상위바이트, reed, is_worn] (0.1초마다 전송)
#define SENSOR_UUID  "19B10002-E8F2-537E-4F6C-D104768A1214"

BLECharacteristic *isWornChar;
BLECharacteristic *sensorChar;
volatile bool connected = false;
uint8_t lastWorn = 0xFF;  // 연결 직후 한 번은 무조건 알림을 보내기 위한 초기값

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    connected = true;
  }
  void onDisconnect(BLEServer *server) override {
    connected = false;
    lastWorn = 0xFF;
    BLEDevice::startAdvertising();  // 끊기면 다시 광고해서 UNO Q가 재연결할 수 있게 함
  }
};

void setup() {
  Serial.begin(115200);

  // 센서 핀 설정
  analogReadResolution(12);
  pinMode(FSR_PIN, INPUT);           // 외부 분압 저항 사용
  pinMode(REED_PIN, INPUT_PULLUP);

  BLEDevice::init(DEVICE_NAME);
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(SERVICE_UUID);
  isWornChar = service->createCharacteristic(
      IS_WORN_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  isWornChar->addDescriptor(new BLE2902());
  sensorChar = service->createCharacteristic(
      SENSOR_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  sensorChar->addDescriptor(new BLE2902());

  uint8_t initWorn = 0;
  isWornChar->setValue(&initWorn, 1);
  uint8_t initSensor[4] = {0, 0, 1, 0};
  sensorChar->setValue(initSensor, 4);
  service->start();

  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(SERVICE_UUID);
  adv->setScanResponse(true);        // 기기명은 스캔 응답으로 전달
  BLEDevice::startAdvertising();

  Serial.println("🪖 ESP32-C3 헬멧 BLE 동작 시작");
}

void loop() {
  int fsrVal = analogRead(FSR_PIN);
  int reedVal = digitalRead(REED_PIN);

  // 착용 조건: FSR 압력 감지(>=FSR_WORN_MIN) AND 버클 결합(LOW)
  uint8_t is_worn = (fsrVal >= FSR_WORN_MIN && reedVal == LOW) ? 1 : 0;
  uint8_t sensor[4] = {(uint8_t)(fsrVal & 0xFF), (uint8_t)(fsrVal >> 8), (uint8_t)reedVal, is_worn};

  // 값은 항상 갱신 (연결 직후 Read로 현재 상태를 받을 수 있게), 알림은 연결 중에만
  isWornChar->setValue(&is_worn, 1);
  sensorChar->setValue(sensor, 4);
  if (connected) {
    if (is_worn != lastWorn) {
      isWornChar->notify();
      lastWorn = is_worn;
    }
    sensorChar->notify();
  }

  Serial.print("FSR: "); Serial.print(fsrVal);
  Serial.print(" | REED: "); Serial.print(reedVal);
  Serial.print(" | IS_WORN: "); Serial.print(is_worn);
  Serial.println(connected ? " | BLE: 연결" : " | BLE: 대기");

  delay(100);
}
