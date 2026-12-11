/*
 * 老街设计师 · 街区灯带固件（整条单色 · v3 慢速自检版）
 * ------------------------------------------------------------
 * 硬件：Arduino UNO + WS2812 灯带（7 颗）
 * 接线：灯带 DIN → D2~D13 / A0~A5 任意引脚（固件全部同时驱动）
 *      灯带 5V  → 5V
 *      灯带 GND → GND（必须共地）
 * 波特率：115200
 *
 * v3 相比上一版改了什么：
 *   1. 自检改成「极慢」：一次只亮一颗、每颗 1 秒，能清楚数到第几颗断掉
 *   2. 自检亮度压到 70 —— 避免 USB 供电被拉垮导致尾部灯珠不亮
 *   3. 去掉 60ms 的快速彩虹（看起来像爆闪），改成 1 圈慢速彩虹
 *   4. 全局亮度上限 BRIGHT_CAP：满 7 颗白光在 USB 供电下会掉压，
 *      所以把 255 压到 170；外接独立 5V 电源后可改成 255
 *
 * 协议（每行一条）：
 *   L,<r>,<g>,<b>,<bright>\n     例：L,205,240,236,255
 */
#include <FastLED.h>

#define NUM_LEDS     7
#define LED_TYPE     WS2812B
#define COLOR_ORDER  GRB
#define BRIGHT_CAP   170        // 全局亮度上限（USB 供电安全值）

CRGB leds[NUM_LEDS];

CRGB    target(255, 233, 192);
CRGB    cur(255, 233, 192);
uint8_t targetBright = 150;
uint8_t curBright    = 150;
bool    dirty        = true;

char    buf[48];
uint8_t bi = 0;

/* 把亮度夹到安全上限 */
uint8_t capB(uint8_t b) { return b > BRIGHT_CAP ? BRIGHT_CAP : b; }

/* ---------- 慢速自检：一颗一颗来，能数清 ---------- */
void selfTest() {
  /* 1. 逐颗点亮（每颗 1 秒，共 2 轮），数一下停在第几颗 */
  for (int round = 0; round < 2; round++) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
    delay(300);
    for (int i = 0; i < NUM_LEDS; i++) {
      leds[i] = CRGB(255, 255, 255);
      FastLED.setBrightness(70);
      FastLED.show();
      Serial.print(F("LED ")); Serial.print(i + 1); Serial.println(F(" ON"));
      delay(1000);
    }
  }
  Serial.println(F("SWEEP DONE"));

  /* 2. 整条暖白，亮度 70，看是否 7 颗全亮且亮度均匀 */
  fill_solid(leds, NUM_LEDS, CRGB(255, 233, 192));
  FastLED.setBrightness(70);
  FastLED.show();
  delay(1500);

  /* 3. 慢速彩虹 1 圈（每步 200ms，不会再像爆闪） */
  for (int k = 0; k < 18; k++) {
    for (int i = 0; i < NUM_LEDS; i++) leds[i] = CHSV((k * 14 + i * 36) & 255, 255, 255);
    FastLED.setBrightness(100);
    FastLED.show();
    delay(200);
  }
  Serial.println(F("SELFTEST DONE"));
}

void parseLine(char *s) {
  if (s[0] == 'L' && s[1] == ',') {
    int r, g, b, br;
    if (sscanf(s, "L,%d,%d,%d,%d", &r, &g, &b, &br) == 4) {
      target       = CRGB(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
      targetBright = capB(constrain(br, 0, 255));
    }
  }
}

void flush(bool force) {
  if (!force && !dirty) return;
  FastLED.setBrightness(capB(curBright));
  fill_solid(leds, NUM_LEDS, cur);
  FastLED.show();
  dirty = false;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("=== OLD-STREET-LED v3 ==="));

  FastLED.addLeds<LED_TYPE, 2,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 3,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 4,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 5,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 6,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 7,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 8,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 9,  COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 10, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 11, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 12, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, 13, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A0, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A1, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A2, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A3, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A4, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.addLeds<LED_TYPE, A5, COLOR_ORDER>(leds, NUM_LEDS);

  FastLED.setDither(0);
  FastLED.setBrightness(70);

  selfTest();

  /* 回到待机暖白 */
  cur         = target;
  curBright   = targetBright;
  flush(true);
  Serial.println(F("READY"));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (bi > 0) { buf[bi] = '\0'; parseLine(buf); bi = 0; dirty = true; }
    } else if (bi < sizeof(buf) - 1) {
      buf[bi++] = c;
    }
  }

  CRGB next = blend(cur, target, 64);
  if (next != cur) { cur = next; dirty = true; }
  if (curBright != targetBright) {
    int d = (int)targetBright - (int)curBright;
    if (abs(d) <= 1) curBright = targetBright;
    else curBright = (uint8_t)((int)curBright + d / 4);
    dirty = true;
  }

  flush(false);
  delay(8);
}
