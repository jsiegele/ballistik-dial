// Panel-Start nach dem Waveshare-Beispiel 07_LVGL_Test (Apache-2.0)
#include "display.h"
#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <lvgl.h>
#include "esp_lcd_sh8601.h"
extern "C" {
#include "read_lcd_id_bsp.h"
}

static const int SIZE = 466;
static const int BUFFER_LINES = SIZE / 10;  // klein, damit neben dem WLAN genug interner Speicher bleibt
static const uint8_t SH8601_ID = 0x86;  // sonst ist ein CO5300 verbaut
static int columnOffset = 0;
static esp_lcd_panel_io_handle_t io;
static lv_color_t *rotated;
static int quarterTurns = 0;

static const uint8_t P00[] = {0x00}, P20[] = {0x20}, P80[] = {0x80}, PFF[] = {0xFF}, TEAR[] = {0x01, 0xD1};
static const sh8601_lcd_init_cmd_t SH8601_INIT[] = {
    {0x11, P00, 0, 120}, {0x44, TEAR, 2, 0}, {0x35, P00, 1, 0}, {0x53, P20, 1, 10},
    {0x51, P00, 1, 10},  {0x29, P00, 0, 10}, {0x51, PFF, 1, 0}};
static const sh8601_lcd_init_cmd_t CO5300_INIT[] = {
    {0x11, P00, 0, 80}, {0xC4, P80, 1, 0},  {0x53, P20, 1, 1}, {0x63, PFF, 1, 1},
    {0x51, P00, 1, 1},  {0x29, P00, 0, 10}, {0x51, PFF, 1, 0}};

static bool flushDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *driver) {
  lv_disp_flush_ready((lv_disp_drv_t *)driver);
  return false;
}

// Dreht den Bildausschnitt im Uhrzeigersinn und gibt seine neue Lage zurück
static lv_area_t rotate(const lv_area_t &from, const lv_color_t *pixels) {
  const int last = SIZE - 1;
  lv_area_t to = from;
  if (quarterTurns == 1) to = {(lv_coord_t)(last - from.y2), from.x1, (lv_coord_t)(last - from.y1), from.x2};
  if (quarterTurns == 2) to = {(lv_coord_t)(last - from.x2), (lv_coord_t)(last - from.y2),
                               (lv_coord_t)(last - from.x1), (lv_coord_t)(last - from.y1)};
  if (quarterTurns == 3) to = {from.y1, (lv_coord_t)(last - from.x2), from.y2, (lv_coord_t)(last - from.x1)};
  int width = lv_area_get_width(&from), height = lv_area_get_height(&from);
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      int target = y * width + x;
      if (quarterTurns == 1) target = x * height + height - 1 - y;
      if (quarterTurns == 2) target = width * height - 1 - target;
      if (quarterTurns == 3) target = (width - 1 - x) * height + y;
      rotated[target] = *pixels++;
    }
  }
  return to;
}

static void flush(lv_disp_drv_t *driver, const lv_area_t *area, lv_color_t *pixels) {
  lv_area_t to = rotate(*area, pixels);
  esp_lcd_panel_draw_bitmap((esp_lcd_panel_handle_t)driver->user_data, to.x1 + columnOffset, to.y1,
                            to.x2 + columnOffset + 1, to.y2 + 1, rotated);
}

// Das Panel nimmt nur gerade Start- und ungerade Endkoordinaten
static void roundArea(lv_disp_drv_t *, lv_area_t *area) {
  area->x1 &= ~1;
  area->y1 &= ~1;
  area->x2 |= 1;
  area->y2 |= 1;
}

static esp_lcd_panel_handle_t startPanel(lv_disp_drv_t *driver) {
  uint8_t id = read_lcd_id();
  bool isSh8601 = id == SH8601_ID;
  columnOffset = isSh8601 ? 0 : 6;
  Serial.printf("Display-ID 0x%02x: %s\n", id, isSh8601 ? "SH8601" : "CO5300");

  const spi_bus_config_t bus = SH8601_PANEL_BUS_QSPI_CONFIG(10, 11, 12, 13, 14, SIZE * SIZE * 2);
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  const esp_lcd_panel_io_spi_config_t ioConfig = SH8601_PANEL_IO_QSPI_CONFIG(GPIO_NUM_9, flushDone, driver);
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ioConfig, &io));

  sh8601_vendor_config_t vendor = {};
  vendor.init_cmds = isSh8601 ? SH8601_INIT : CO5300_INIT;
  vendor.init_cmds_size = 7;
  vendor.flags.use_qspi_interface = 1;
  esp_lcd_panel_dev_config_t config = {};
  config.reset_gpio_num = (gpio_num_t)21;
  config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  config.bits_per_pixel = 16;
  config.vendor_config = &vendor;
  esp_lcd_panel_handle_t panel;
  ESP_ERROR_CHECK(esp_lcd_new_panel_sh8601(io, &config, &panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
  return panel;
}

void displayBegin() {
  static lv_disp_draw_buf_t buffer;
  static lv_disp_drv_t driver;
  lv_init();
  lv_disp_drv_init(&driver);

  size_t pixels = SIZE * BUFFER_LINES;
  lv_color_t *drawn = (lv_color_t *)heap_caps_malloc(pixels * sizeof(lv_color_t), MALLOC_CAP_DMA);
  rotated = (lv_color_t *)heap_caps_malloc(pixels * sizeof(lv_color_t), MALLOC_CAP_DMA);
  assert(drawn && rotated);
  lv_disp_draw_buf_init(&buffer, drawn, nullptr, pixels);

  driver.hor_res = SIZE;
  driver.ver_res = SIZE;
  driver.flush_cb = flush;
  driver.rounder_cb = roundArea;
  driver.draw_buf = &buffer;
  driver.user_data = startPanel(&driver);
  lv_disp_drv_register(&driver);
}

void setBrightness(uint8_t value) {
  // Im QSPI-Betrieb steckt der Befehl in einem 32-Bit-Wort: 0x02 = Register schreiben
  esp_lcd_panel_io_tx_param(io, 0x02 << 24 | 0x51 << 8, &value, 1);
}

void setRotation(int turns) {
  quarterTurns = turns;
  lv_obj_invalidate(lv_scr_act());
}
