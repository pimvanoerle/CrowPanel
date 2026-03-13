/*
 * CrowPanel Advance 7.0 (V3.0 / DIS08070H) — Simple test app
 *
 * Tests: display, touch, and serial output.
 * No SquareLine Studio dependency.
 *
 * Required Arduino libraries:
 *   - LVGL 8.3.3  (lv_conf.h next to the lvgl library folder)
 *   - LovyanGFX 1.2.19+
 *
 * Board: ESP32S3 Dev Module, 4MB flash, OPI PSRAM, huge_app partition
 */

#include "pins_config.h"
#include "LovyanGFX_Driver.h"

#include <Arduino.h>
#include <lvgl.h>
#include <Wire.h>

#define TFT_BL 2

LGFX gfx;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t *buf;
static lv_color_t *buf1;

static lv_obj_t *lbl_taps;
static lv_obj_t *lbl_coords;
static int tap_count = 0;

/* ---------- LVGL display flush ---------- */
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
  gfx.pushImageDMA(area->x1, area->y1,
                   area->x2 - area->x1 + 1,
                   area->y2 - area->y1 + 1,
                   (lgfx::rgb565_t *)&color_p->full);
  lv_disp_flush_ready(disp);
}

/* ---------- LVGL touch read ---------- */
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
{
  uint16_t x, y;
  bool touched = gfx.getTouch(&x, &y);
  if (touched) {
    data->state   = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;

    char cbuf[48];
    snprintf(cbuf, sizeof(cbuf), "Touch: x=%d  y=%d", x, y);
    lv_label_set_text(lbl_coords, cbuf);
    Serial.printf("Touch: x=%d  y=%d\n", x, y);
  } else {
    data->state = LV_INDEV_STATE_REL;
    lv_label_set_text(lbl_coords, "Touch: -");
  }
  delay(15);
}

/* ---------- button event ---------- */
static void btn_cb(lv_event_t *e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
    tap_count++;
    char buf[32];
    snprintf(buf, sizeof(buf), "Tapped  %d  time%s!", tap_count, tap_count == 1 ? "" : "s");
    lv_label_set_text(lbl_taps, buf);
    Serial.printf("Button tapped — count: %d\n", tap_count);
  }
}

/* ---------- build UI ---------- */
static void build_ui()
{
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x0d1117), LV_PART_MAIN);

  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "CrowPanel Test App");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_24, LV_PART_MAIN);
  lv_obj_set_style_text_color(title, lv_color_hex(0xffffff), LV_PART_MAIN);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);

  lv_obj_t *sub = lv_label_create(scr);
  lv_label_set_text(sub, "Display OK    Touch OK    Serial OK");
  lv_obj_set_style_text_color(sub, lv_color_hex(0x58a6ff), LV_PART_MAIN);
  lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 66);

  lv_obj_t *btn = lv_btn_create(scr);
  lv_obj_set_size(btn, 320, 90);
  lv_obj_align(btn, LV_ALIGN_CENTER, 0, -20);
  lv_obj_set_style_bg_color(btn, lv_color_hex(0x238636), LV_PART_MAIN);
  lv_obj_set_style_bg_color(btn, lv_color_hex(0x2ea043), LV_STATE_PRESSED);
  lv_obj_set_style_radius(btn, 12, LV_PART_MAIN);
  lv_obj_add_event_cb(btn, btn_cb, LV_EVENT_CLICKED, NULL);

  lbl_taps = lv_label_create(btn);
  lv_label_set_text(lbl_taps, "Tap me!");
  lv_obj_set_style_text_font(lbl_taps, &lv_font_montserrat_20, LV_PART_MAIN);
  lv_obj_set_style_text_color(lbl_taps, lv_color_hex(0xffffff), LV_PART_MAIN);
  lv_obj_center(lbl_taps);

  lbl_coords = lv_label_create(scr);
  lv_label_set_text(lbl_coords, "Touch: -");
  lv_obj_set_style_text_color(lbl_coords, lv_color_hex(0x8b949e), LV_PART_MAIN);
  lv_obj_align(lbl_coords, LV_ALIGN_BOTTOM_MID, 0, -24);
}

/* ---------- V3.0 PCA9557 GT911 reset (via Wire / I2C_NUM_0) ---------- */
static void pca_write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(0x18);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

/* ---------- setup ---------- */
void setup()
{
  Serial.begin(115200);
  Serial.println("Booting CrowPanel V3.0 Test...");

  // V3.0: GPIO38 must be pulled LOW before I2C init
  pinMode(38, OUTPUT);
  digitalWrite(38, LOW);

  // PCA9557 GT911 reset sequence
  // IO0=RST, IO1=INT. IO2-IO7 are kept HIGH — they control other board functions
  // (driving them all LOW kills the GT911 power rail).
  // GT911 address: IO1=LOW during RST release → 0x5D
  // (INT is HIGH on this board after release, selecting 0x5D not 0x14)
  Wire.begin(19, 20);
  pca_write(0x03, 0x00);  // all pins → output
  pca_write(0x01, 0xFC);  // IO0=LOW (RST), IO1=LOW (INT), IO2-IO7=HIGH
  delay(20);
  pca_write(0x01, 0xFD);  // IO0=HIGH (RST released), IO1=LOW, IO2-IO7=HIGH
  delay(100);
  pca_write(0x03, 0x02);  // IO1 → input (release INT pin)
  Wire.end();             // Release GPIO19/20 for LovyanGFX Touch_GT911 (I2C_NUM_1)
  delay(50);

  // Display + touch init (Touch_GT911 on I2C_NUM_1, addr 0x5D)
  gfx.init();
  gfx.initDMA();
  gfx.startWrite();
  gfx.fillScreen(TFT_BLACK);

  // Backlight via LEDC PWM on GPIO2 (ESP32 core 3.x API)
  ledcAttach(TFT_BL, 300, 8);
  ledcWrite(TFT_BL, 255);  // full brightness

  // LVGL
  lv_init();
  size_t buf_size = sizeof(lv_color_t) * LCD_H_RES * LCD_V_RES;
  buf  = (lv_color_t *)heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);
  buf1 = (lv_color_t *)heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);
  lv_disp_draw_buf_init(&draw_buf, buf, buf1, LCD_H_RES * LCD_V_RES);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res  = LCD_H_RES;
  disp_drv.ver_res  = LCD_V_RES;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type    = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  delay(100);
  gfx.fillScreen(TFT_BLACK);
  build_ui();

  Serial.println("Setup done — CrowPanel V3.0 Test running.");
}

/* ---------- loop ---------- */
void loop()
{
  lv_timer_handler();
  delay(5);
}
