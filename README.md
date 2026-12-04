# ARMTRON Follower

M5Stack Tab5 を使って ARMTRON（ロボットアーム）を制御するArduinoスケッチです。  
最大3台のIMUセンサーからUDPでデータを受信し、Pololu Maestroを通じてサーボを操作します。

## システム構成

```
[IMU x3 (ESP32等)]
    │ UDP (Wi-Fi)
    ▼
[M5Stack Tab5] ── UART (Grove) ──► [Pololu Maestro] ──► [Servo x6]
```

- M5Stack Tab5がWi-Fi APとして動作
- IMUデバイスはUDPでroll/pitch/yawを送信
- Tab5はMaestro Compact Protocolでサーボを制御

## ハードウェア

| 部品 | 備考 |
|------|------|
| M5Stack Tab5 | メインコントローラ (1280x800タッチスクリーン) |
| Pololu Maestro | サーボコントローラ、Grove TX=53 / RX=54 |
| IMUセンサー | 最大3台、Wi-Fi UDP送信 |
| サーボ | 6ch、-90°〜+90° |

## セットアップ

### 1. 認証情報の設定

```bash
cp armtron_credentials.h.example armtron_credentials.h
```

`armtron_credentials.h` を編集してSSIDとパスワードを設定してください。

```cpp
#define WIFI_SSID "your_ssid_here"
#define WIFI_PASS "your_password_here"
```

### 2. 依存ライブラリ

Arduino IDEのライブラリマネージャからインストール：

- [M5Unified](https://github.com/m5stack/M5Unified)

### 3. 書き込み

Arduino IDEでボードを `M5Stack Tab5` に設定してスケッチを書き込みます。

## 画面モード

### SETUP タブ
起動後、IMUデバイスが接続されると一覧表示されます。  
各デバイスに `BASE` / `ARM` / `HAND` の役割を割り当て、`CONFIRM` で確定します。

### SERVO タブ
6本のスライダーで各サーボを手動操作します。  
- ドラッグで角度調整（-90°〜+90°）
- `0` ボタンで中立位置に戻す

### IMU タブ
3台のIMUのroll/pitch/yawをリアルタイム表示します。  
BASE基準の相対角度（dR/dP/dY）も表示されます。  
`CALIB` ボタンでキャリブレーションコマンドを送信できます。

## 通信仕様

| 項目 | 値 |
|------|----|
| UDP IMUポート | 12345 |
| UDP SYNCポート | 12346 |
| 時刻同期間隔 | 1000 ms |
| Maestro UART | 9600 bps |

## ファイル構成

```
armtron_follower/
├── armtron_follower.ino   # メインスケッチ
├── armtron_common.h       # 共通定義（パケット構造体等）
├── armtron_credentials.h  # Wi-Fi認証情報 ※gitignore対象
├── armtron_credentials.h.example  # 認証情報テンプレート
├── constants.h            # 画面レイアウト定数
├── wifi_ap.h              # Wi-Fi AP / UDP処理
├── imu_screen.h           # IMU画面
└── setup_screen.h         # セットアップ画面
```
