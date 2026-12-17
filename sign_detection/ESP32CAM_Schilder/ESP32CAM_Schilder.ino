#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid      = "";
const char* password  = "";
const char* serverUrl = "http://192.168.0.102:5000/predict";   // Enter the laptop's IPv4 address!

// Get the value of "result" from the server response: {"result":"sign_stop","score":"87.3%"}
String jsonWert(const String& json, const char* key) {
  int a = json.indexOf(String("\"") + key + "\"");
  if (a < 0) return "";
  int doppelpunkt = json.indexOf(':', a);
  int q1 = json.indexOf('"', doppelpunkt + 1);
  int q2 = json.indexOf('"', q1 + 1);
  if (doppelpunkt < 0 || q1 < 0 || q2 < 0) return "";
  return json.substring(q1 + 1, q2);
}

void schildAuswerten(const String& schild, const String& score) {
  if      (schild == "sign_stop")         Serial.println(">>> STOP");
  else if (schild == "sign_limit_ten")    Serial.println(">>> LIMIT 10");
  else if (schild == "sign_limit_none")   Serial.println(">>> SPEED LIMIT LIFTED");
  else if (schild == "sign_no_entry")     Serial.println(">>> NO ENTRY");
  else if (schild == "sign_construction") Serial.println(">>> CONSTRUCTION");
  else if (schild == "sign_keep_left")    Serial.println(">>> KEEP LEFT");
  else if (schild == "sign_keep_right")   Serial.println(">>> KEEP RIGHT");
  else if (schild == "no_sign")           Serial.println(">>> No sign");
  else                                    Serial.println(">>> No stable result");
  // Add the vehicle's reaction here later.
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.println("Connecting Wifi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connected: " + WiFi.localIP().toString());

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = 5;
  config.pin_d1 = 18;
  config.pin_d2 = 19;
  config.pin_d3 = 21;
  config.pin_d4 = 36;
  config.pin_d5 = 39;
  config.pin_d6 = 34;
  config.pin_d7 = 35;
  config.pin_xclk = 0;
  config.pin_pclk = 22;
  config.pin_vsync = 25;
  config.pin_href = 23;
  config.pin_sscb_sda = 26;
  config.pin_sscb_scl = 27;
  config.pin_pwdn = 32;
  config.pin_reset = -1;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;   // 640x480: Signs appear larger in the image. Too slow? -> FRAMESIZE_CIF
  config.jpeg_quality = 12;
  config.fb_count = 1;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera could not be started!");
    while (true);
  }

  sensor_t* s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 1);
  s->set_saturation(s, 1);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1);
  s->set_ae_level(s, 0);
  s->set_gain_ctrl(s, 1);
  s->set_agc_gain(s, 0);
  s->set_lenc(s, 1);

  // Discard the first few frames (while exposure settles)
  for (int i = 0; i < 5; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
    delay(100);
  }
  Serial.println("Camera ready.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost - reconnecting...");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("No camera image received.");
    return;
  }

  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/octet-stream");
  int httpResponseCode = http.POST(fb->buf, fb->len);
  esp_camera_fb_return(fb);   // Image has been sent -> free memory immediately

  if (httpResponseCode > 0) {
    String response = http.getString();
    String schild = jsonWert(response, "result");
    String score  = jsonWert(response, "score");
    Serial.println("Response: " + schild + " (" + score + ")");
    schildAuswerten(schild, score);
  } else {
    Serial.println("HTTP error: " + String(httpResponseCode) + "  (Server running? IP correct? Firewall?)");
  }
  http.end();

  delay(300);
}
