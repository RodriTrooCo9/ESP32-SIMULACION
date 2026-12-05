// ==============================================================================
// sht31.chip.c - Wokwi Custom Chip I2C: Sensirion SHT31 (Dirección 0x44)
// Compatible con la librería RobTillaart/SHT31 usada en la tesis
// ==============================================================================

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

#define SHT31_I2C_ADDR 0x44

typedef struct {
  uint32_t temp_attr;
  uint32_t hum_attr;
  uint8_t tx_buf[6];
  uint8_t tx_idx;
} chip_state_t;

// CRC-8 Sensirion (polinomio 0x31, valor inicial 0xFF)
static uint8_t sht31_crc8(uint8_t msb, uint8_t lsb) {
  uint8_t crc = 0xFF;
  uint8_t data[2] = {msb, lsb};
  for (int i = 0; i < 2; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      if (crc & 0x80) {
        crc = (uint8_t)((crc << 1) ^ 0x31);
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

static void prepare_measurement(chip_state_t *chip) {
  float temp_c = attr_read_float(chip->temp_attr);
  float hum_rh = attr_read_float(chip->hum_attr);

  if (temp_c < -45.0f) temp_c = -45.0f;
  if (temp_c > 130.0f) temp_c = 130.0f;
  if (hum_rh < 0.0f) hum_rh = 0.0f;
  if (hum_rh > 100.0f) hum_rh = 100.0f;

  // Fórmulas inversas oficiales del datasheet SHT31:
  // T = -45 + 175 * raw_t / 65535  =>  raw_t = (T + 45) * 65535 / 175
  // RH = 100 * raw_h / 65535       =>  raw_h = RH * 65535 / 100
  uint16_t raw_t = (uint16_t)(((temp_c + 45.0f) * 65535.0f) / 175.0f);
  uint16_t raw_h = (uint16_t)((hum_rh * 65535.0f) / 100.0f);

  chip->tx_buf[0] = (uint8_t)(raw_t >> 8);
  chip->tx_buf[1] = (uint8_t)(raw_t & 0xFF);
  chip->tx_buf[2] = sht31_crc8(chip->tx_buf[0], chip->tx_buf[1]);

  chip->tx_buf[3] = (uint8_t)(raw_h >> 8);
  chip->tx_buf[4] = (uint8_t)(raw_h & 0xFF);
  chip->tx_buf[5] = sht31_crc8(chip->tx_buf[3], chip->tx_buf[4]);
  chip->tx_idx = 0;
}

static bool on_i2c_connect(void *user_data, uint32_t address, bool read) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (read) {
    prepare_measurement(chip);
  }
  return true;
}

static uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (chip->tx_idx < 6) {
    return chip->tx_buf[chip->tx_idx++];
  }
  return 0xFF;
}

static bool on_i2c_write(void *user_data, uint8_t data) {
  (void)user_data;
  (void)data;
  return true; // Acepta comandos de medición (0x2400, 0x2C06, soft reset, etc.)
}

static void on_i2c_disconnect(void *user_data) {
  (void)user_data;
}

void chip_init(void) {
  chip_state_t *chip = calloc(1, sizeof(chip_state_t));
  chip->temp_attr = attr_init_float("temperature", 16.5f);
  chip->hum_attr = attr_init_float("humidity", 68.0f);

  const i2c_config_t i2c_config = {
    .user_data = chip,
    .address = SHT31_I2C_ADDR,
    .scl = pin_init("SCL", INPUT),
    .sda = pin_init("SDA", INPUT),
    .connect = on_i2c_connect,
    .read = on_i2c_read,
    .write = on_i2c_write,
    .disconnect = on_i2c_disconnect,
  };
  i2c_init(&i2c_config);
  printf("[SHT31 Custom Chip] Inicializado en I2C 0x%02X\n", SHT31_I2C_ADDR);
}
