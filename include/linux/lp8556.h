#ifndef __LP8556_H
#define __LP8556_H

#define I2C_DEV_INFO(addr) \
	{.dev_addr = addr >> 1, .client = NULL}

#define LP8556_I2C_ADDRESS 0x2C

enum {
	LP8556_BRIGHTNESS_CTRL_REG = 0x00,
	LP8556_DEVICE_CTRL_REG = 0x01,
	LP8556_FULLBRIGHT_LSB_REG = 0x10,
	LP8556_FULLBRIGHT_MSB_REG = 0x11,
	LP8556_LED_STRING_EN_REG = 0x16,
	LP8556_EPROM_CFG1_REG = 0xA1,
	LP8556_EPROM_CFG2_REG = 0xA2,
	LP8556_EPROM_CFG3_REG = 0xA3,
	LP8556_EPROM_CFG4_REG = 0xA4,
	LP8556_EPROM_CFG7_REG = 0xA7,
	LP8556_EPROM_CFG8_REG = 0xA8,
	LP8556_EPROM_CFG9_REG = 0xA9
};

int lp8556_init(void);
void lp8556_enable(int enable);
void lp8556_read_bytes(int addr, uint8_t *data);
void lp8556_write_bytes(unsigned char addr, unsigned char value);
void lp8556_write_brightness(int brightness);
bool lp8556_flash_get(void);
void lp8556_flash_set(int enable, int duration, int current_ua);
void lp8556_enter_aod(void);
void lp8556_exit_aod(void);

#endif
