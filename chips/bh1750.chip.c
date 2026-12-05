// ==============================================================================
// bh1750.chip.c - Wokwi Custom Chip I2C: ROHM BH1750 (Dirección 0x23)
// Compatible con la librería claws/BH1750 usada en la tesis
// ==============================================================================

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

#define BH1750_I2C_ADDR 0x23

typedef struct {
  uint32_t lux_attr;
  uint8_t tx_buf[2];
  uint8_t tx_idx;
} chip_state_t;

static void prepare_lux(chip_state_t *chip) {
  float lux = attr_read_float(chip->lux_attr);
  if (lux < 0.0f) lux = 0.0f;
  if (lux > 54612.0f) lux = 54612.0f;

  // Datasheet BH1750: lux = raw / 1.2 => raw = lux * 1.2
  uint16_t raw = (uint16_t)(lux * 1.2f);
  chip->tx_buf[0] = (uint8_t)(raw >> 8);
  chip->tx_buf[1] = (uint8_t)(raw & 0xFF);
  chip->tx_idx = 0;
}

static bool on_i2c_connect(void *user_data, uint32_t address, bool read) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (read) {
    prepare_lux(chip);
  }
  return true;
}

static uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  if (chip->tx_idx < 2) {
    return chip->tx_buf[chip->tx_idx++];
  }
  return 0xFF;
}

static bool on_i2c_write(void *user_data, uint8_t data) {
  (void)user_data;
  (void)data;
  return true; // Acepta modos 0x10 (CONTINUOUS_HIGH_RES_MODE), Power On (0x01), Reset (0x07)
}

static void on_i2c_disconnect(void *user_data) {
  (void)user_data;
}

void chip_init(void) {
  chip_state_t *chip = calloc(1, sizeof(chip_state_t));
  chip->lux_attr = attr_init_float("lux", 12000.0f);

  const i2c_config_t i2c_config = {
    .user_data = chip,
    .address = BH1750_I2C_ADDR,
    .scl = pin_init("SCL", INPUT),
    .sda = pin_init("SDA", INPUT),
    .connect = on_i2c_connect,
    .read = on_i2c_read,
    .write = on_i2c_write,
    .disconnect = on_i2c_disconnect,
  };
  i2c_init(&i2c_config);
  printf("[BH1750 Custom Chip] Inicializado en I2C 0x%02X\n", BH1750_I2C_ADDR);
}
