#ifndef __NT50358A_H
#define __NT50358A_H

#define I2C_DEV_INFO(addr) \
	{.dev_addr = addr >> 1, .client = NULL}

#define NT50358A_I2C_ADDRESS 0x3E

int nt50358a_init(void);
void nt50358a_read_bytes(int addr, uint8_t *data);
void nt50358a_write_bytes(unsigned char addr, unsigned char value);

#endif
