#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

#define SERVICE_UUID        "12345678-1234-1234-1234-123456789012"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-210987654321"

int relayPin = 13; // GPIO13にリレーを接続

BLECharacteristic *pCharacteristic;

void setup() {
  Serial.begin(115200);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW); // 初期状態はリレーOFF

  // BLEの初期化
  BLEDevice::init("ESP32_BLE_Control");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // キャラクタリスティックの作成（読み書き可能）
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY |
                      BLECharacteristic::PROPERTY_INDICATE);

  pService->start();

  // アドバタイズ開始（スマホから検出可能にする）
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  BLEDevice::startAdvertising();

  Serial.println("BLE Ready. Waiting for connection...");
}

void loop() {
  // BLEで送られてくるデータをチェック（ArduinoのString型を利用）
  String value = pCharacteristic->getValue();
  if (value.length() > 0) {
    int data = value.toInt();  // 文字列を整数に変換
    Serial.print("Received data: ");
    Serial.println(data);

    // 受信値が50を超えている場合のみ実行
    if (data > 50) {
      int onTime = 10000;  // 50超えの場合はデフォルト10秒ON
      if (data > 100) {
        onTime = 20000;  // 100を超えた場合は20秒ON
      }
      digitalWrite(relayPin, HIGH); // リレーON（ソレノイド開く）
      Serial.print("Relay ON for ");
      Serial.print(onTime / 1000);
      Serial.println(" seconds.");
      delay(onTime); // 指定時間ON
      digitalWrite(relayPin, LOW);  // リレーOFF（ソレノイド閉じる）
      Serial.println("Relay OFF.");
    } else {
      digitalWrite(relayPin, LOW);  // 50以下の場合はリレーOFF
      Serial.println("Data below threshold. Relay remains OFF.");
    }
    pCharacteristic->setValue("");  // 受信データをクリア
  }
  delay(500);  // BLEデータ受信用の短い待機
}
