#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// ========= 在这里改你家WiFi =========
const char* WIFI_SSID     = "";
const char* WIFI_PASSWORD = "";
// ===================================

WebServer server(80);

String wifiList;
String bleList;

// 扫描 WiFi
void scanWiFi() {
  wifiList = "";
  int n = WiFi.scanNetworks();
  if (n == 0) {
    wifiList = "<tr><td colspan='4'>未找到WiFi</td></tr>";
  } else {
    for (int i = 0; i < n; i++) {
      wifiList += "<tr>";
      wifiList += "<td>";
      wifiList += WiFi.SSID(i);
      wifiList += "</td>";
      wifiList += "<td>";
      wifiList += WiFi.BSSIDstr(i);
      wifiList += "</td>";
      wifiList += "<td>";
      wifiList += WiFi.RSSI(i);
      wifiList += " dBm</td>";
      wifiList += "<td>信道:";
      wifiList += WiFi.channel(i);
      wifiList += "</td>";
      wifiList += "</tr>";
    }
  }
  WiFi.scanDelete();
}

// 蓝牙扫描回调
class MyCallBack : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) override {
    bleList += "<tr>";
    bleList += "<td>";
    if (advertisedDevice.haveName()) {
      bleList += advertisedDevice.getName().c_str();
    } else {
      bleList += "未知设备";
    }
    bleList += "</td>";
    bleList += "<td>";
    bleList += advertisedDevice.getAddress().toString().c_str();
    bleList += "</td>";
    bleList += "<td>";
    bleList += advertisedDevice.getRSSI();
    bleList += " dBm</td>";
    bleList += "</tr>";
  }
};

// 扫描蓝牙
void scanBLE() {
  bleList = "";
  BLEScan* scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new MyCallBack());
  scan->setActiveScan(true);
  scan->start(1);
  scan->clearResults();
}

// 网页
void handleRoot() {
  scanWiFi();
  scanBLE();

  String page = "<!DOCTYPE html>";
  page += "<html>";
  page += "<head>";
  page += "<meta charset='UTF-8'>";
  page += "<meta http-equiv='refresh' content='3'>";
  page += "<title>ESP32 扫描工具</title>";
  page += "<style>";
  page += "body{background:#111;color:#fff;font-size:15px;}";
  page += "table{width:100%;border-collapse:collapse;}";
  page += "td,th{border:1px solid #666;padding:8px;text-align:center;}";
  page += "h2{color:#00ffcc;}";
  page += "</style>";
  page += "</head>";
  page += "<body>";

  page += "<h2>📶 2.4G WiFi 设备</h2>";
  page += "<table>";
  page += "<tr><th>WiFi名称</th><th>MAC</th><th>信号</th><th>信道</th></tr>";
  page += wifiList;
  page += "</table>";

  page += "<h2>🔵 蓝牙设备</h2>";
  page += "<table>";
  page += "<tr><th>设备名</th><th>MAC</th><th>信号</th></tr>";
  page += bleList;
  page += "</table>";

  page += "</body></html>";

  server.send(200, "text/html", page);
}

void setup() {
  Serial.begin(115200);

  // 连接WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi 连接成功！");
  Serial.print("访问地址：");
  Serial.println(WiFi.localIP());

  BLEDevice::init("ESP32-SCANNER");
  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient();
}