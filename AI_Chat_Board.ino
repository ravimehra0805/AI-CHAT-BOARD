#include <Arduino.h>
#include <WiFi.h>
#include <driver/i2s.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"
#define XHIOCHI_ENDPOINT ""
#define XHIOCHI_API_KEY ""
enum FaceState {
  FACE_BOOT,
  FACE_CONNECTING,
  FACE_IDLE,
  FACE_LISTENING,
  FACE_THINKING,
  FACE_SPEAKING,
  FACE_ERROR
};
#define OLED_SDA 21
#define OLED_SCL 22
#define FRAME_MS 50

static Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool oledOk = false;
static FaceState st = FACE_BOOT;
static char note[24] = "";
static uint32_t lastDraw = 0;

bool faceBegin() {
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledOk) oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  if (!oledOk) {
    Serial.println("[face] OLED not found (tried 0x3C, 0x3D)");
    return false;
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.display();
  return true;
}

void faceSet(FaceState s, const char *msg) {
  st = s;
  if (msg) {
    strncpy(note, msg, sizeof(note) - 1);
    note[sizeof(note) - 1] = 0;
  } else {
    note[0] = 0;
  }
}

static void drawEyes(int dx, int h) {
  uint32_t now = millis();
  bool blink = (now % 4000) < 150;
  int eh = blink ? 4 : h;
  oled.fillRoundRect(30 + dx, 24 - eh / 2, 26, eh, 6, SSD1306_WHITE);
  oled.fillRoundRect(72 + dx, 24 - eh / 2, 26, eh, 6, SSD1306_WHITE);
}

static void drawNote() {
  if (!note[0]) return;
  oled.setTextSize(1);
  oled.setCursor(0, 56);
  oled.print(note);
}

static void drawDots(int y) {
  int phase = (millis() / 300) % 3;
  for (int i = 0; i < 3; i++)
    oled.fillCircle(52 + i * 12, y, i == phase ? 3 : 1, SSD1306_WHITE);
}

void faceUpdate() {
  if (!oledOk) return;
  uint32_t now = millis();
  if (now - lastDraw < FRAME_MS) return;
  lastDraw = now;

  oled.clearDisplay();

  switch (st) {
    case FACE_BOOT: {
      oled.setTextSize(2);
      oled.setCursor(16, 8);
      oled.print("Xhiochi");
      oled.drawRect(14, 36, 100, 8, SSD1306_WHITE);
      int w = (now / 15) % 96;
      oled.fillRect(16, 38, w, 4, SSD1306_WHITE);
      drawNote();
      break;
    }
    case FACE_CONNECTING: {
      drawEyes(0, 16);
      oled.setTextSize(1);
      oled.setCursor(40, 40);
      oled.print("WiFi");
      drawDots(50);
      if (note[0]) {  
        oled.fillRect(0, 54, 128, 10, SSD1306_BLACK);
        drawNote();
      }
      break;
    }
    case FACE_IDLE: {
      drawEyes(0, 28);
      oled.fillRoundRect(52, 46, 24, 3, 1, SSD1306_WHITE);  
      drawNote();
      break;
    }
    case FACE_LISTENING: {
      drawEyes(0, 34);
      for (int i = 0; i < 3; i++) {  
        int bh = 4 + (int)(6 * fabs(sin(now / 110.0 + i * 1.7)));
        oled.fillRect(3 + i * 5, 24 - bh / 2, 3, bh, SSD1306_WHITE);
        oled.fillRect(122 - i * 5, 24 - bh / 2, 3, bh, SSD1306_WHITE);
      }
      oled.fillRoundRect(58, 46, 12, 3, 1, SSD1306_WHITE);
      drawNote();
      break;
    }
    case FACE_THINKING: {
      int dx = (int)(8 * sin(now / 400.0));
      drawEyes(dx, 20);
      drawDots(50);
      break;
    }
    case FACE_SPEAKING: {
      drawEyes(0, 22);
      int mh = 3 + (int)(10 * fabs(sin(now / 90.0)));
      oled.fillRoundRect(50, 44, 28, mh, 3, SSD1306_WHITE);
      drawNote();
      break;
    }
    case FACE_ERROR: {
      // X eyes
      for (int e = 0; e < 2; e++) {
        int x = e ? 72 : 30;
        oled.drawLine(x, 12, x + 24, 36, SSD1306_WHITE);
        oled.drawLine(x, 36, x + 24, 12, SSD1306_WHITE);
        oled.drawLine(x + 1, 12, x + 25, 36, SSD1306_WHITE);
        oled.drawLine(x + 1, 36, x + 25, 12, SSD1306_WHITE);
      }
      oled.fillRoundRect(52, 44, 24, 3, 1, SSD1306_WHITE);
      drawNote();
      break;
    }
  }
  oled.display();
}
static inline bool aiConfigured() {
  return strlen(XHIOCHI_ENDPOINT) > 0 && strlen(XHIOCHI_API_KEY) > 0;
}
static inline bool aiBegin() {
  Serial.println("[ai] protocol not implemented - send Xhiochi API docs");
  return false;
}
static inline void aiSendAudio(const int16_t *samples, size_t n) {
  (void)samples;
  (void)n;
}
static inline void aiFinish() {}
static inline int aiReplyStatus() { return -1; }
static inline int aiReadAudio(int16_t *out, size_t max) {
  (void)out;
  (void)max;
  return -1;
}
static inline void aiEnd() {}
#define PIN_MIC_SD   35   
#define PIN_MIC_SCK  25
#define PIN_MIC_WS   26
#define PIN_SPK_DIN  14
#define PIN_SPK_BCLK 32
#define PIN_SPK_LRC  27
#define PIN_LED      18
#define MIC_PORT      I2S_NUM_0
#define SPK_PORT      I2S_NUM_1
#define SAMPLE_RATE   16000
#define CHUNK         256            
#define MIC_RIGHT     false          
#define MIC_SHIFT     14             
#define VAD_THRESHOLD 500          
#define SILENCE_MS    120
#define MAX_LISTEN_MS 8000
#define REPLY_TIMEOUT_MS 20000
#define ECHO_MAX      32000          
static FaceState state = FACE_BOOT;
static uint32_t stateSince = 0;
static uint32_t lastVoice = 0, listenStart = 0, holdoffUntil = 0;
static uint32_t lastWifiTry = 0;
static bool useAi = false;
static int16_t *echoBuf = nullptr;
static size_t echoLen = 0, echoPos = 0;
struct LedPattern { uint16_t period, onMs; };
static LedPattern ledPat = {1000, 1000};

static void ledForState(FaceState s) {
  switch (s) {
    case FACE_BOOT:       ledPat = {1000, 1000}; break;  
    case FACE_CONNECTING: ledPat = {500, 250};   break;  
    case FACE_IDLE:       ledPat = {2000, 60};   break;  
    case FACE_LISTENING:  ledPat = {1000, 1000}; break;  
    case FACE_THINKING:   ledPat = {200, 100};   break;  
    case FACE_SPEAKING:   ledPat = {600, 450};   break;  
    case FACE_ERROR:      ledPat = {300, 60};    break;  
  }
}

static void ledUpdate() {
  digitalWrite(PIN_LED, (millis() % ledPat.period) < ledPat.onMs ? HIGH : LOW);
}

static void setState(FaceState s, const char *msg) {
  state = s;
  stateSince = millis();
  faceSet(s, msg);
  ledForState(s);
}
static bool micBegin() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  c.sample_rate = SAMPLE_RATE;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  c.channel_format = MIC_RIGHT ? I2S_CHANNEL_FMT_ONLY_RIGHT : I2S_CHANNEL_FMT_ONLY_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  c.dma_buf_count = 6;
  c.dma_buf_len = 256;
  c.use_apll = false;

  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = PIN_MIC_SCK;
  p.ws_io_num = PIN_MIC_WS;
  p.data_out_num = I2S_PIN_NO_CHANGE;
  p.data_in_num = PIN_MIC_SD;

  if (i2s_driver_install(MIC_PORT, &c, 0, NULL) != ESP_OK) return false;
  if (i2s_set_pin(MIC_PORT, &p) != ESP_OK) return false;
  i2s_zero_dma_buffer(MIC_PORT);
  return true;
}

static bool spkBegin() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = SAMPLE_RATE;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  c.dma_buf_count = 8;
  c.dma_buf_len = 256;
  c.use_apll = false;
  c.tx_desc_auto_clear = true;

  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = PIN_SPK_BCLK;
  p.ws_io_num = PIN_SPK_LRC;
  p.data_out_num = PIN_SPK_DIN;
  p.data_in_num = I2S_PIN_NO_CHANGE;

  if (i2s_driver_install(SPK_PORT, &c, 0, NULL) != ESP_OK) return false;
  if (i2s_set_pin(SPK_PORT, &p) != ESP_OK) return false;
  i2s_zero_dma_buffer(SPK_PORT);
  return true;
}
static size_t micRead(int16_t *out, size_t n) {
  static int32_t raw[CHUNK];
  if (n > CHUNK) n = CHUNK;
  size_t bytes = 0;
  i2s_read(MIC_PORT, raw, n * sizeof(int32_t), &bytes, 100 / portTICK_PERIOD_MS);
  size_t got = bytes / sizeof(int32_t);
  for (size_t i = 0; i < got; i++) {
    int32_t v = raw[i] >> MIC_SHIFT;
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    out[i] = (int16_t)v;
  }
  return got;
}
static void spkWrite(const int16_t *mono, size_t n) {
  static int16_t st2[CHUNK * 2];
  if (n > CHUNK) n = CHUNK;
  for (size_t i = 0; i < n; i++) {
    st2[2 * i] = mono[i];
    st2[2 * i + 1] = mono[i];
  }
  size_t written = 0;
  i2s_write(SPK_PORT, st2, n * 2 * sizeof(int16_t), &written, portMAX_DELAY);
}

static uint32_t level(const int16_t *s, size_t n) {
  if (!n) return 0;
  uint32_t sum = 0;
  for (size_t i = 0; i < n; i++) sum += abs((int)s[i]);
  return sum / n;
}
static bool startCapture() {
  if (useAi) return aiBegin();
  echoBuf = (int16_t *)malloc(ECHO_MAX * sizeof(int16_t));
  echoLen = echoPos = 0;
  return echoBuf != nullptr;
}

static void pushAudio(const int16_t *s, size_t n) {
  if (useAi) { aiSendAudio(s, n); return; }
  if (!echoBuf) return;
  size_t room = ECHO_MAX - echoLen;
  if (n > room) n = room;
  memcpy(echoBuf + echoLen, s, n * sizeof(int16_t));
  echoLen += n;
}

static bool captureFull() { return !useAi && echoLen >= ECHO_MAX; }

static void finishCapture() { if (useAi) aiFinish(); }
static int pollReply() {
  if (useAi) return aiReplyStatus();
  return (millis() - stateSince > 500) ? 1 : 0;
}
static int pullAudio(int16_t *out, size_t max) {
  if (useAi) return aiReadAudio(out, max);
  if (!echoBuf || echoPos >= echoLen) return -1;
  size_t n = echoLen - echoPos;
  if (n > max) n = max;
  memcpy(out, echoBuf + echoPos, n * sizeof(int16_t));
  echoPos += n;
  return (int)n;
}

static void endSession() {
  if (useAi) aiEnd();
  if (echoBuf) { free(echoBuf); echoBuf = nullptr; }
  echoLen = echoPos = 0;
}

static void fail(const char *msg) {
  Serial.printf("[error] %s\n", msg);
  endSession();
  setState(FACE_ERROR, msg);
}
static void wifiTick() {
  if (!useAi) return;  
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiTry < 10000) return;
  lastWifiTry = millis();
  Serial.println("[wifi] reconnecting");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}
void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(PIN_LED, OUTPUT);
  ledForState(FACE_BOOT);
  digitalWrite(PIN_LED, HIGH);

  bool oledOk = faceBegin();
  setState(FACE_BOOT, "Starting...");
  for (int i = 0; i < 30; i++) { faceUpdate(); ledUpdate(); delay(20); }

  if (!micBegin()) { Serial.println("[i2s] mic init failed"); setState(FACE_ERROR, "Mic init failed"); while (true) { faceUpdate(); ledUpdate(); delay(20); } }
  if (!spkBegin()) { Serial.println("[i2s] speaker init failed"); setState(FACE_ERROR, "Speaker init failed"); while (true) { faceUpdate(); ledUpdate(); delay(20); } }
  if (!oledOk) Serial.println("[face] continuing without OLED");

  useAi = aiConfigured();

  if (useAi) {
    setState(FACE_CONNECTING, "Connecting...");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
      faceUpdate(); ledUpdate(); delay(20);
    }
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[wifi] failed, will keep retrying");
      setState(FACE_ERROR, "WiFi failed");
      t0 = millis();
      while (millis() - t0 < 2500) { faceUpdate(); ledUpdate(); delay(20); }
    } else {
      Serial.printf("[wifi] connected, IP %s\n", WiFi.localIP().toString().c_str());
    }
  } else {
    Serial.println("[mode] ECHO (no Xhiochi endpoint/key configured)");
  }

  setState(FACE_IDLE, useAi ? "Ready" : "Echo mode");
  Serial.printf("[heap] free %u bytes\n", ESP.getFreeHeap());
}

void loop() {
  static int16_t buf[CHUNK];
  uint32_t now = millis();

  faceUpdate();
  ledUpdate();
  wifiTick();

  switch (state) {
    case FACE_IDLE: {
      size_t n = micRead(buf, CHUNK);
      if (now < holdoffUntil || n == 0) break;  
      if (level(buf, n) > VAD_THRESHOLD) {
        if (useAi && WiFi.status() != WL_CONNECTED) { fail("No WiFi"); break; }
        if (!startCapture()) { fail("AI not ready"); break; }
        setState(FACE_LISTENING, nullptr);
        lastVoice = listenStart = now;
        pushAudio(buf, n);
      }
      break;
    }
    case FACE_LISTENING: {
      size_t n = micRead(buf, CHUNK);
      if (n) {
        pushAudio(buf, n);
        if (level(buf, n) > VAD_THRESHOLD) lastVoice = now;
      }
      if (now - lastVoice > SILENCE_MS || now - listenStart > MAX_LISTEN_MS || captureFull()) {
        finishCapture();
        setState(FACE_THINKING, nullptr);
      }
      break;
    }
    case FACE_THINKING: {
      int r = pollReply();
      if (r > 0) setState(FACE_SPEAKING, nullptr);
      else if (r < 0) fail("No reply");
      else if (now - stateSince > REPLY_TIMEOUT_MS) fail("Timeout");
      break;
    }
    case FACE_SPEAKING: {
      int n = pullAudio(buf, CHUNK);
      if (n > 0) {
        spkWrite(buf, n);
      } else if (n < 0) {
        endSession();
        i2s_zero_dma_buffer(SPK_PORT);
        holdoffUntil = millis() + 600;
        setState(FACE_IDLE, useAi ? "Ready" : "Echo mode");
      }
      break;
    }
    case FACE_ERROR: {
      if (now - stateSince > 3000) setState(FACE_IDLE, useAi ? "Ready" : "Echo mode");
      break;
    }
    default: break;
  }
}
