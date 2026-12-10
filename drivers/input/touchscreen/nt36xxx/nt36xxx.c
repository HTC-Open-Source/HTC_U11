/*
 * Copyright (C) 2010 - 2017 Novatek, Inc.
 *
 * $Revision: 16485 $
 * $Date: 2017-09-14 10:10:52 +0800 (週四, 14 九月 2017) $
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/gpio.h>
#include <linux/proc_fs.h>
#include <asm/uaccess.h>
#include <linux/input/mt.h>
#include <linux/wakelock.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>

#if defined(CONFIG_FB)
#include <linux/notifier.h>
#include <linux/fb.h>
#elif defined(CONFIG_HAS_EARLYSUSPEND)
#include <linux/earlysuspend.h>
#endif

#include "nt36xxx.h"

#if NVT_TOUCH_EXT_PROC
#ifdef HTC_FEATURE
extern int32_t nvt_extra_proc_init(struct nvt_ts_data* ts);
#else
extern int32_t nvt_extra_proc_init(void);
#endif
#endif 
#if NVT_TOUCH_MP
extern int32_t nvt_mp_proc_init(void);
#endif

struct nvt_ts_data *ts;

#if !defined(HTC_FEATURE)
static struct workqueue_struct *nvt_wq;
#endif

#if BOOT_UPDATE_FIRMWARE
static struct workqueue_struct *nvt_fwu_wq;
extern void Boot_Update_Firmware(struct work_struct *work);
#endif

#if defined(CONFIG_FB)
static int fb_notifier_callback(struct notifier_block *self, unsigned long event, void *data);
#elif defined(CONFIG_HAS_EARLYSUSPEND)
static void nvt_ts_early_suspend(struct early_suspend *h);
static void nvt_ts_late_resume(struct early_suspend *h);
#endif

static const struct nvt_ts_mem_map NT36772_memory_map = {
	.EVENT_BUF_ADDR           = 0x11E00,
	.RAW_PIPE0_ADDR           = 0x10000,
	.RAW_PIPE0_Q_ADDR         = 0,
	.RAW_PIPE1_ADDR           = 0x12000,
	.RAW_PIPE1_Q_ADDR         = 0,
	.BASELINE_ADDR            = 0x10E70,
	.BASELINE_Q_ADDR          = 0,
	.BASELINE_BTN_ADDR        = 0x12E70,
	.BASELINE_BTN_Q_ADDR      = 0,
	.DIFF_PIPE0_ADDR          = 0x10830,
	.DIFF_PIPE0_Q_ADDR        = 0,
	.DIFF_PIPE1_ADDR          = 0x12830,
	.DIFF_PIPE1_Q_ADDR        = 0,
	.RAW_BTN_PIPE0_ADDR       = 0x10E60,
	.RAW_BTN_PIPE0_Q_ADDR     = 0,
	.RAW_BTN_PIPE1_ADDR       = 0x12E60,
	.RAW_BTN_PIPE1_Q_ADDR     = 0,
	.DIFF_BTN_PIPE0_ADDR      = 0x10E68,
	.DIFF_BTN_PIPE0_Q_ADDR    = 0,
	.DIFF_BTN_PIPE1_ADDR      = 0x12E68,
	.DIFF_BTN_PIPE1_Q_ADDR    = 0,
	.READ_FLASH_CHECKSUM_ADDR = 0x14000,
	.RW_FLASH_DATA_ADDR       = 0x14002,
};

static const struct nvt_ts_mem_map NT36525_memory_map = {
	.EVENT_BUF_ADDR           = 0x11A00,
	.RAW_PIPE0_ADDR           = 0x10000,
	.RAW_PIPE0_Q_ADDR         = 0,
	.RAW_PIPE1_ADDR           = 0x12000,
	.RAW_PIPE1_Q_ADDR         = 0,
	.BASELINE_ADDR            = 0x10B08,
	.BASELINE_Q_ADDR          = 0,
	.BASELINE_BTN_ADDR        = 0x12B08,
	.BASELINE_BTN_Q_ADDR      = 0,
	.DIFF_PIPE0_ADDR          = 0x1064C,
	.DIFF_PIPE0_Q_ADDR        = 0,
	.DIFF_PIPE1_ADDR          = 0x1264C,
	.DIFF_PIPE1_Q_ADDR        = 0,
	.RAW_BTN_PIPE0_ADDR       = 0x10634,
	.RAW_BTN_PIPE0_Q_ADDR     = 0,
	.RAW_BTN_PIPE1_ADDR       = 0x12634,
	.RAW_BTN_PIPE1_Q_ADDR     = 0,
	.DIFF_BTN_PIPE0_ADDR      = 0x10AFC,
	.DIFF_BTN_PIPE0_Q_ADDR    = 0,
	.DIFF_BTN_PIPE1_ADDR      = 0x12AFC,
	.DIFF_BTN_PIPE1_Q_ADDR    = 0,
	.READ_FLASH_CHECKSUM_ADDR = 0x14000,
	.RW_FLASH_DATA_ADDR       = 0x14002,
};

static const struct nvt_ts_mem_map NT36870_memory_map = {
	.EVENT_BUF_ADDR           = 0x25000,
	.RAW_PIPE0_ADDR           = 0x20000,
	.RAW_PIPE0_Q_ADDR         = 0x204C8,
	.RAW_PIPE1_ADDR           = 0x23000,
	.RAW_PIPE1_Q_ADDR         = 0x234C8,
	.BASELINE_ADDR            = 0x21350,
	.BASELINE_Q_ADDR          = 0x21818,
	.BASELINE_BTN_ADDR        = 0x24350,
	.BASELINE_BTN_Q_ADDR      = 0x24358,
	.DIFF_PIPE0_ADDR          = 0x209B0,
	.DIFF_PIPE0_Q_ADDR        = 0x20E78,
	.DIFF_PIPE1_ADDR          = 0x239B0,
	.DIFF_PIPE1_Q_ADDR        = 0x23E78,
	.RAW_BTN_PIPE0_ADDR       = 0x20990,
	.RAW_BTN_PIPE0_Q_ADDR     = 0x20998,
	.RAW_BTN_PIPE1_ADDR       = 0x23990,
	.RAW_BTN_PIPE1_Q_ADDR     = 0x23998,
	.DIFF_BTN_PIPE0_ADDR      = 0x21340,
	.DIFF_BTN_PIPE0_Q_ADDR    = 0x21348,
	.DIFF_BTN_PIPE1_ADDR      = 0x24340,
	.DIFF_BTN_PIPE1_Q_ADDR    = 0x24348,
	.READ_FLASH_CHECKSUM_ADDR = 0x24000,
	.RW_FLASH_DATA_ADDR       = 0x24002,
};

static const struct nvt_ts_mem_map NT36676F_memory_map = {
	.EVENT_BUF_ADDR           = 0x11A00,
	.RAW_PIPE0_ADDR           = 0x10000,
	.RAW_PIPE0_Q_ADDR         = 0,
	.RAW_PIPE1_ADDR           = 0x12000,
	.RAW_PIPE1_Q_ADDR         = 0,
	.BASELINE_ADDR            = 0x10B08,
	.BASELINE_Q_ADDR          = 0,
	.BASELINE_BTN_ADDR        = 0x12B08,
	.BASELINE_BTN_Q_ADDR      = 0,
	.DIFF_PIPE0_ADDR          = 0x1064C,
	.DIFF_PIPE0_Q_ADDR        = 0,
	.DIFF_PIPE1_ADDR          = 0x1264C,
	.DIFF_PIPE1_Q_ADDR        = 0,
	.RAW_BTN_PIPE0_ADDR       = 0x10634,
	.RAW_BTN_PIPE0_Q_ADDR     = 0,
	.RAW_BTN_PIPE1_ADDR       = 0x12634,
	.RAW_BTN_PIPE1_Q_ADDR     = 0,
	.DIFF_BTN_PIPE0_ADDR      = 0x10AFC,
	.DIFF_BTN_PIPE0_Q_ADDR    = 0,
	.DIFF_BTN_PIPE1_ADDR      = 0x12AFC,
	.DIFF_BTN_PIPE1_Q_ADDR    = 0,
	.READ_FLASH_CHECKSUM_ADDR = 0x14000,
	.RW_FLASH_DATA_ADDR       = 0x14002,
};

#define NVT_ID_BYTE_MAX 6
struct nvt_ts_trim_id_table {
	uint8_t id[NVT_ID_BYTE_MAX];
	uint8_t mask[NVT_ID_BYTE_MAX];
	const struct nvt_ts_mem_map *mmap;
	uint8_t carrier_system;
};

static const struct nvt_ts_trim_id_table trim_id_table[] = {
	{.id = {0x55, 0x00, 0xFF, 0x00, 0x00, 0x00}, .mask = {1, 1, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0x55, 0x72, 0xFF, 0x00, 0x00, 0x00}, .mask = {1, 1, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xAA, 0x00, 0xFF, 0x00, 0x00, 0x00}, .mask = {1, 1, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xAA, 0x72, 0xFF, 0x00, 0x00, 0x00}, .mask = {1, 1, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x72, 0x67, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x70, 0x66, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x70, 0x67, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x72, 0x66, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36772_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x25, 0x65, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36525_memory_map, .carrier_system = 0},
	{.id = {0xFF, 0xFF, 0xFF, 0x70, 0x68, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36870_memory_map, .carrier_system = 1},
	{.id = {0xFF, 0xFF, 0xFF, 0x76, 0x66, 0x03}, .mask = {0, 0, 0, 1, 1, 1},
		.mmap = &NT36676F_memory_map, .carrier_system = 0}
};

#if TOUCH_KEY_NUM > 0
const uint16_t touch_key_array[TOUCH_KEY_NUM] = {
	KEY_BACK,
	KEY_HOME,
	KEY_MENU
};
#endif

#if WAKEUP_GESTURE
const uint16_t gesture_key_array[] = {
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
	KEY_POWER,  
};
#endif

#ifdef HTC_FEATURE
uint32_t debug_mask = 0;
#endif

static uint8_t bTouchIsAwake = 0;

int32_t CTP_I2C_READ(struct i2c_client *client, uint16_t address, uint8_t *buf, uint16_t len)
{
	struct i2c_msg msgs[2];
	int32_t ret = -1;
	int32_t retries = 0;

	msgs[0].flags = !I2C_M_RD;
	msgs[0].addr  = address;
	msgs[0].len   = 1;
	msgs[0].buf   = &buf[0];

	msgs[1].flags = I2C_M_RD;
	msgs[1].addr  = address;
	msgs[1].len   = len - 1;
	msgs[1].buf   = &buf[1];

	while (retries < 5) {
		ret = i2c_transfer(client->adapter, msgs, 2);
		if (ret == 2)	break;
		retries++;
	}

	if (unlikely(retries == 5)) {
		NVT_ERR("error, ret=%d\n", ret);
		ret = -EIO;
	}

	return ret;
}

int32_t CTP_I2C_READ_DUMMY(struct i2c_client *client, uint16_t address)
{
	uint8_t buf[8] = {0};
	int32_t ret = -1;

	ret = CTP_I2C_READ(client, address, buf, 2);
	if (ret < 0)
		NVT_ERR("CTP_I2C_READ_DUMMY failed.(%d)\n", ret);

	return ret;
}

int32_t CTP_I2C_WRITE(struct i2c_client *client, uint16_t address, uint8_t *buf, uint16_t len)
{
	struct i2c_msg msg;
	int32_t ret = -1;
	int32_t retries = 0;

	msg.flags = !I2C_M_RD;
	msg.addr  = address;
	msg.len   = len;
	msg.buf   = buf;

	while (retries < 5) {
		ret = i2c_transfer(client->adapter, &msg, 1);
		if (ret == 1)	break;
		retries++;
	}

	if (unlikely(retries == 5)) {
		NVT_ERR("error, ret=%d\n", ret);
		ret = -EIO;
	}

	return ret;
}


void nvt_sw_reset_idle(void)
{
	uint8_t buf[4]={0};

	NVT_LOG("%s:\n", __func__);

	
	buf[0]=0x00;
	buf[1]=0xA5;
	CTP_I2C_WRITE(ts->client, I2C_HW_Address, buf, 2);

	msleep(15);
}

void nvt_bootloader_reset(void)
{
	uint8_t buf[8] = {0};

	NVT_LOG("%s:\n", __func__);

	
	buf[0] = 0x00;
	buf[1] = 0x69;
	CTP_I2C_WRITE(ts->client, I2C_HW_Address, buf, 2);

	
	msleep(35);
}

int32_t nvt_clear_fw_status(void)
{
	uint8_t buf[8] = {0};
	int32_t i = 0;
	const int32_t retry = 20;

	for (i = 0; i < retry; i++) {
		
		buf[0] = 0xFF;
		buf[1] = (ts->mmap->EVENT_BUF_ADDR >> 16) & 0xFF;
		buf[2] = (ts->mmap->EVENT_BUF_ADDR >> 8) & 0xFF;
		CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 3);

		
		buf[0] = EVENT_MAP_HANDSHAKING_or_SUB_CMD_BYTE;
		buf[1] = 0x00;
		CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);

		
		buf[0] = EVENT_MAP_HANDSHAKING_or_SUB_CMD_BYTE;
		buf[1] = 0xFF;
		CTP_I2C_READ(ts->client, I2C_FW_Address, buf, 2);

		if (buf[1] == 0x00)
			break;

		msleep(10);
	}

	if (i >= retry) {
		NVT_ERR("failed, i=%d, buf[1]=0x%02X\n", i, buf[1]);
		return -1;
	} else {
		return 0;
	}
}

int32_t nvt_check_fw_status(void)
{
	uint8_t buf[8] = {0};
	int32_t i = 0;
	const int32_t retry = 50;

	for (i = 0; i < retry; i++) {
		
		buf[0] = 0xFF;
		buf[1] = (ts->mmap->EVENT_BUF_ADDR >> 16) & 0xFF;
		buf[2] = (ts->mmap->EVENT_BUF_ADDR >> 8) & 0xFF;
		CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 3);

		
		buf[0] = EVENT_MAP_HANDSHAKING_or_SUB_CMD_BYTE;
		buf[1] = 0x00;
		CTP_I2C_READ(ts->client, I2C_FW_Address, buf, 2);

		if ((buf[1] & 0xF0) == 0xA0)
			break;

		msleep(10);
	}

	if (i >= retry) {
		NVT_ERR("failed, i=%d, buf[1]=0x%02X\n", i, buf[1]);
		return -1;
	} else {
		return 0;
	}
}

int32_t nvt_check_fw_reset_state(RST_COMPLETE_STATE check_reset_state)
{
	uint8_t buf[8] = {0};
	int32_t ret = 0;
	int32_t retry = 0;

	while (1) {
		msleep(10);

		
		buf[0] = EVENT_MAP_RESET_COMPLETE;
		buf[1] = 0x00;
		CTP_I2C_READ(ts->client, I2C_FW_Address, buf, 6);

		if ((buf[1] >= check_reset_state) && (buf[1] <= RESET_STATE_MAX)) {
			ret = 0;
			break;
		}

		retry++;
		if(unlikely(retry > 100)) {
			NVT_ERR("error, retry=%d, buf[1]=0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X\n", retry, buf[1], buf[2], buf[3], buf[4], buf[5]);
			ret = -1;
			break;
		}
	}

	return ret;
}

int32_t nvt_read_pid(void)
{
	uint8_t buf[3] = {0};
	int32_t ret = 0;

	
	buf[0] = 0xFF;
	buf[1] = (ts->mmap->EVENT_BUF_ADDR >> 16) & 0xFF;
	buf[2] = (ts->mmap->EVENT_BUF_ADDR >> 8) & 0xFF;
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 3);

	
	buf[0] = EVENT_MAP_PROJECTID;
	buf[1] = 0x00;
	buf[2] = 0x00;
	CTP_I2C_READ(ts->client, I2C_FW_Address, buf, 3);

	ts->nvt_pid = (buf[2] << 8) + buf[1];
	

	NVT_LOG("PID=%04X\n", ts->nvt_pid);

	return ret;
}

int32_t nvt_get_fw_info(void)
{
	uint8_t buf[64] = {0};
	uint32_t retry_count = 0;
	int32_t ret = 0;

info_retry:
	
	buf[0] = 0xFF;
	buf[1] = (ts->mmap->EVENT_BUF_ADDR >> 16) & 0xFF;
	buf[2] = (ts->mmap->EVENT_BUF_ADDR >> 8) & 0xFF;
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 3);

	
	buf[0] = EVENT_MAP_FWINFO;
	CTP_I2C_READ(ts->client, I2C_FW_Address, buf, 17);
	ts->fw_ver = buf[1];
	ts->x_num = buf[3];
	ts->y_num = buf[4];
	ts->abs_x_max = (uint16_t)((buf[5] << 8) | buf[6]);
	ts->abs_y_max = (uint16_t)((buf[7] << 8) | buf[8]);
	ts->max_button_num = buf[11];

	
	if ((buf[1] + buf[2]) != 0xFF) {
		NVT_ERR("FW info is broken! fw_ver=0x%02X, ~fw_ver=0x%02X\n", buf[1], buf[2]);
		ts->fw_ver = 0;
		ts->x_num = 18;
		ts->y_num = 32;
		ts->abs_x_max = 1080;
		ts->abs_y_max = 1920;
		ts->max_button_num = 0;

		if(retry_count < 3) {
			retry_count++;
			NVT_ERR("retry_count=%d\n", retry_count);
			goto info_retry;
		} else {
			NVT_ERR("Set default fw_ver=0, x_num=18, y_num=32, abs_x_max=1080, abs_y_max=1920, max_button_num=0!\n");
			ret = -1;
		}
	} else {
		ret = 0;
	}

	
	nvt_read_pid();

	return ret;
}

#if NVT_TOUCH_PROC
static struct proc_dir_entry *NVT_proc_entry;
#define DEVICE_NAME	"NVTflash"

static ssize_t nvt_flash_read(struct file *file, char __user *buff, size_t count, loff_t *offp)
{
	uint8_t str[68] = {0};
	int32_t ret = -1;
	int32_t retries = 0;
	int8_t i2c_wr = 0;

	if (count > sizeof(str)) {
		NVT_ERR("error count=%zu\n", count);
		return -EFAULT;
	}

	if (copy_from_user(str, buff, count)) {
		NVT_ERR("copy from user error\n");
		return -EFAULT;
	}

	i2c_wr = str[0] >> 7;

	if (i2c_wr == 0) {	
		while (retries < 20) {
			ret = CTP_I2C_WRITE(ts->client, (str[0] & 0x7F), &str[2], str[1]);
			if (ret == 1)
				break;
			else
				NVT_ERR("error, retries=%d, ret=%d\n", retries, ret);

			retries++;
		}

		if (unlikely(retries == 20)) {
			NVT_ERR("error, ret = %d\n", ret);
			return -EIO;
		}

		return ret;
	} else if (i2c_wr == 1) {	
		while (retries < 20) {
			ret = CTP_I2C_READ(ts->client, (str[0] & 0x7F), &str[2], str[1]);
			if (ret == 2)
				break;
			else
				NVT_ERR("error, retries=%d, ret=%d\n", retries, ret);

			retries++;
		}

		
		if (retries < 20) {
			if (copy_to_user(buff, str, count))
				return -EFAULT;
		}

		if (unlikely(retries == 20)) {
			NVT_ERR("error, ret = %d\n", ret);
			return -EIO;
		}

		return ret;
	} else {
		NVT_ERR("Call error, str[0]=%d\n", str[0]);
		return -EFAULT;
	}
}

static int32_t nvt_flash_open(struct inode *inode, struct file *file)
{
	struct nvt_flash_data *dev;

	dev = kmalloc(sizeof(struct nvt_flash_data), GFP_KERNEL);
	if (dev == NULL) {
		NVT_ERR("Failed to allocate memory for nvt flash data\n");
		return -ENOMEM;
	}

	rwlock_init(&dev->lock);
	file->private_data = dev;

	return 0;
}

static int32_t nvt_flash_close(struct inode *inode, struct file *file)
{
	struct nvt_flash_data *dev = file->private_data;

	if (dev)
		kfree(dev);

	return 0;
}

static const struct file_operations nvt_flash_fops = {
	.owner = THIS_MODULE,
	.open = nvt_flash_open,
	.release = nvt_flash_close,
	.read = nvt_flash_read,
};

static int32_t nvt_flash_proc_init(void)
{
	NVT_proc_entry = proc_create(DEVICE_NAME, 0444, NULL,&nvt_flash_fops);
	if (NVT_proc_entry == NULL) {
		NVT_ERR("Failed!\n");
		return -ENOMEM;
	} else {
		NVT_LOG("Succeeded!\n");
	}

	NVT_LOG("============================================================\n");
	NVT_LOG("Create /proc/NVTflash\n");
	NVT_LOG("============================================================\n");

	return 0;
}
#endif

#if WAKEUP_GESTURE
#define GESTURE_WORD_C			12
#define GESTURE_WORD_W			13
#define GESTURE_WORD_V			14
#define GESTURE_DOUBLE_CLICK	15
#define GESTURE_WORD_Z			16
#define GESTURE_WORD_M			17
#define GESTURE_WORD_O			18
#define GESTURE_WORD_e			19
#define GESTURE_WORD_S			20
#define GESTURE_SLIDE_UP		21
#define GESTURE_SLIDE_DOWN		22
#define GESTURE_SLIDE_LEFT		23
#define GESTURE_SLIDE_RIGHT		24

static struct wake_lock gestrue_wakelock;

void nvt_ts_wakeup_gesture_report(uint8_t gesture_id)
{
	uint32_t keycode = 0;

	NVT_LOG("gesture_id = %d\n", gesture_id);

	switch (gesture_id) {
		case GESTURE_WORD_C:
			NVT_LOG("Gesture : Word-C.\n");
			keycode = gesture_key_array[0];
			break;
		case GESTURE_WORD_W:
			NVT_LOG("Gesture : Word-W.\n");
			keycode = gesture_key_array[1];
			break;
		case GESTURE_WORD_V:
			NVT_LOG("Gesture : Word-V.\n");
			keycode = gesture_key_array[2];
			break;
		case GESTURE_DOUBLE_CLICK:
			NVT_LOG("Gesture : Double Click.\n");
			keycode = gesture_key_array[3];
			break;
		case GESTURE_WORD_Z:
			NVT_LOG("Gesture : Word-Z.\n");
			keycode = gesture_key_array[4];
			break;
		case GESTURE_WORD_M:
			NVT_LOG("Gesture : Word-M.\n");
			keycode = gesture_key_array[5];
			break;
		case GESTURE_WORD_O:
			NVT_LOG("Gesture : Word-O.\n");
			keycode = gesture_key_array[6];
			break;
		case GESTURE_WORD_e:
			NVT_LOG("Gesture : Word-e.\n");
			keycode = gesture_key_array[7];
			break;
		case GESTURE_WORD_S:
			NVT_LOG("Gesture : Word-S.\n");
			keycode = gesture_key_array[8];
			break;
		case GESTURE_SLIDE_UP:
			NVT_LOG("Gesture : Slide UP.\n");
			keycode = gesture_key_array[9];
			break;
		case GESTURE_SLIDE_DOWN:
			NVT_LOG("Gesture : Slide DOWN.\n");
			keycode = gesture_key_array[10];
			break;
		case GESTURE_SLIDE_LEFT:
			NVT_LOG("Gesture : Slide LEFT.\n");
			keycode = gesture_key_array[11];
			break;
		case GESTURE_SLIDE_RIGHT:
			NVT_LOG("Gesture : Slide RIGHT.\n");
			keycode = gesture_key_array[12];
			break;
		default:
			break;
	}

	if (keycode > 0) {
		input_report_key(ts->input_dev, keycode, 1);
		input_sync(ts->input_dev);
		input_report_key(ts->input_dev, keycode, 0);
		input_sync(ts->input_dev);
	}
}
#endif

#ifdef HTC_FEATURE
void nvt_set_irq_enable(bool enable)
{
	NVT_LOG("%s: %s\n", __func__, enable ? "enable" : "disable");

	if (ts->irq_enabled == enable) {
		NVT_ERR("irq already %s\n", ts->irq_enabled ? "enabled" : "disabled");
		return;
	}

	if (enable)
		enable_irq(ts->client->irq);
	else
		disable_irq(ts->client->irq);

	ts->irq_enabled = enable;
}

void nvt_set_tp_config(TP_CFG_DATA_TYPE cfg, uint8_t value)
{
	uint8_t buf[2] = {0};

	if (atomic_read(&ts->firmware_updating)) {
		NVT_LOG("%s: firmware updating, skip cfg setting (%#x %d)\n",
			__func__, cfg, value);
		return;
	}

	switch (cfg) {
	case TP_CFG_I2C_SWITCH:
		NVT_LOG("%s: TP_CFG_I2C_SWITCH: %d\n", __func__, value);
		ts->hub_tp_cfg.tp_switch = value;
#ifdef CONFIG_NANOHUB_TP_SWITCH
		nanohub_tp_status(ts->hub_tp_cfg.status);
#endif
		break;
	case TP_CFG_GLOVE_MODE:
		if(ts->support_glove) {
			NVT_LOG("%s: TP_CFG_GLOVE_MODE: %d\n", __func__, value);
			buf[0] = EVENT_MAP_HOST_CMD;
			if (value)
				buf[1] = 0x71;
			else
				buf[1] = 0x72;
			CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
			ts->hub_tp_cfg.glove = value;
		}
		else {
			NVT_LOG("%s: glove mode is not supported!!!\n", __func__);
		}
		break;
	case TP_CFG_HALL_MODE:
		
		break;
	case TP_CFG_LCD_MODE:
		NVT_LOG("%s: TP_CFG_LCD_MODE: %d\n", __func__, value);
		ts->hub_tp_cfg.lcd_mode = value;
#ifdef CONFIG_NANOHUB_AOD
		nanohub_tp_mode(ts->hub_tp_cfg.lcd_mode);
#endif
		break;
	default:
		NVT_LOG("%s: incorrect cfg %#x\n", __func__, cfg);
		return;
		break;
	}

	return;
}

void nvt_set_hopping_debug_mode(bool enable)
{
	uint8_t buf[2] = {0};
	NVT_LOG("Set hopping debug log %s\n", enable ? "on" : "off");
	buf[0] = EVENT_MAP_HOST_CMD;
	if (enable)
		buf[1] = 0x79;
	else
		buf[1] = 0x7A;
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
}

static int novatek_pinctrl_configure(struct nvt_ts_data *ts, bool active)
{
	struct pinctrl_state *set_state;
	int retval;

	if (active) {
		set_state = pinctrl_lookup_state(ts->tp_pinctrl, "pmx_ts_active");
		if (IS_ERR(set_state)) {
			NVT_ERR("cannot get ts pinctrl active state\n");
			return PTR_ERR(set_state);
		}
	} else {
		set_state = pinctrl_lookup_state(ts->tp_pinctrl, "pmx_ts_suspend");
		if (IS_ERR(set_state)) {
			NVT_ERR("cannot get ts pinctrl sleep state\n");
			return PTR_ERR(set_state);
		}
	}
	retval = pinctrl_select_state(ts->tp_pinctrl, set_state);
	if (retval) {
		NVT_ERR("cannot set ts pinctrl state\n");
		return retval;
	}

	return 0;
}
#endif

#ifdef CONFIG_OF
static void nvt_parse_dt(struct device *dev)
{
	struct device_node *np = dev->of_node;
#ifdef HTC_FEATURE
	u32 value;
#endif

	ts->irq_gpio = of_get_named_gpio_flags(np, "novatek,irq-gpio", 0, &ts->irq_flags);

#ifdef HTC_FEATURE
	if(ts->irq_gpio < 0)
		ts->irq_gpio = -1;
#endif

	NVT_LOG("novatek,irq-gpio=%d\n", ts->irq_gpio);

#ifdef HTC_FEATURE
	if (of_property_read_u32(np, "novatek,support-glove", &value)) {
		NVT_LOG("%s: fail to request glove mode setting\n", __func__);
		ts->support_glove = 0;
	} else {
		ts->support_glove = value;
		NVT_LOG("%s: set support glove mode %d\n", __func__, value);
	}

	ts->switch_gpio = of_get_named_gpio_flags(np, "novatek,switch-gpio", 0, &ts->switch_flags);
	if(ts->switch_gpio < 0)
		ts->switch_gpio = -1;
	NVT_LOG("switch-gpio=%d\n", ts->switch_gpio);

	ts->reset_gpio = of_get_named_gpio_flags(np, "novatek,reset-gpio", 0, &ts->reset_flags);
	if(ts->reset_gpio < 0)
		ts->reset_gpio = -1;

	ts->power_gpio = of_get_named_gpio_flags(np, "novatek,power-gpio", 0, &ts->power_flags);
	if(ts->power_gpio < 0)
		ts->power_gpio = -1;
	NVT_LOG("irq-gpio=%d, reset-gpio=%d, power-gpio=%d\n",
			ts->irq_gpio, ts->reset_gpio, ts->power_gpio);
#endif
}
#else
static void nvt_parse_dt(struct device *dev)
{
	ts->irq_gpio = NVTTOUCH_INT_PIN;
}
#endif

static int nvt_gpio_config(struct nvt_ts_data *ts)
{
	int32_t ret = 0;

	
	if (gpio_is_valid(ts->irq_gpio)) {
		ret = gpio_request_one(ts->irq_gpio, GPIOF_IN, "NVT-int");
		if (ret) {
			NVT_ERR("Failed to request NVT-int GPIO\n");
			goto err_request_irq_gpio;
		}
	}

	return ret;

err_request_irq_gpio:
	return ret;
}

#define POINT_DATA_LEN 65
#ifdef HTC_FEATURE
static void nvt_ts_input_report(void)
#else
static void nvt_ts_work_func(struct work_struct *work)
#endif
{
	int32_t ret = -1;
	uint8_t point_data[POINT_DATA_LEN + 1] = {0};
	uint32_t position = 0;
	uint32_t input_x = 0;
	uint32_t input_y = 0;
	uint32_t input_w = 0;
	uint32_t input_p = 0;
	uint8_t input_id = 0;
#if MT_PROTOCOL_B
	uint8_t press_id[TOUCH_MAX_FINGER_NUM] = {0};
#endif 
	int32_t i = 0;
	int32_t finger_cnt = 0;

	mutex_lock(&ts->lock);

#ifdef HTC_FEATURE
	if (debug_mask & TOUCH_BREAKDOWN_TIME)
		getnstimeofday(&ts->tp_read_start_time);
	if (debug_mask & TOUCH_BREAKDOWN_LOG)
		pr_info("[TP][KPI] %s: CTP_I2C_READ START\n", __func__);
#endif

	ret = CTP_I2C_READ(ts->client, I2C_FW_Address, point_data, POINT_DATA_LEN + 1);
	if (ret < 0) {
		NVT_ERR("CTP_I2C_READ failed.(%d)\n", ret);
		goto XFER_ERROR;
	}

#ifdef HTC_FEATURE
	if (debug_mask & TOUCH_BREAKDOWN_TIME)
		getnstimeofday(&ts->tp_read_done_time);
	if (debug_mask & TOUCH_BREAKDOWN_LOG)
		pr_info("[TP][KPI] %s: CTP_I2C_READ DONE\n", __func__);

	
	if (debug_mask & SHOW_INT_I2C_BUF) {
		for (i = 0; i < 10; i++) {
			NVT_LOG("Data %2d: %02X %02X %02X %02X %02X %02X\n",
					i,
					point_data[1+i*6], point_data[2+i*6],
					point_data[3+i*6], point_data[4+i*6],
					point_data[5+i*6], point_data[6+i*6]);
		}
	}
#else
#endif

#if WAKEUP_GESTURE
	if (bTouchIsAwake == 0) {
		input_id = (uint8_t)(point_data[1] >> 3);
		nvt_ts_wakeup_gesture_report(input_id);
#if !defined(HTC_FEATURE)
		enable_irq(ts->client->irq);
#endif
		mutex_unlock(&ts->lock);
		return;
	}
#endif

	finger_cnt = 0;

	for (i = 0; i < ts->max_touch_num; i++) {
		position = 1 + 6 * i;
		input_id = (uint8_t)(point_data[position + 0] >> 3);
		if ((input_id == 0) || (input_id > ts->max_touch_num))
			continue;

		if (((point_data[position] & 0x07) == 0x01) || ((point_data[position] & 0x07) == 0x02)
				|| ((point_data[position] & 0x07) == 0x06)) {	
			input_x = (uint32_t)(point_data[position + 1] << 4) + (uint32_t) (point_data[position + 3] >> 4);
			input_y = (uint32_t)(point_data[position + 2] << 4) + (uint32_t) (point_data[position + 3] & 0x0F);
			if ((input_x < 0) || (input_y < 0))
				continue;
			if ((input_x > ts->abs_x_max) || (input_y > ts->abs_y_max))
				continue;
			input_w = (uint32_t)(point_data[position + 4]);
			if (input_w == 0)
				input_w = 1;
#ifdef HTC_FEATURE
			input_p = 1;
#else
			if (i < 2) {
				input_p = (uint32_t)(point_data[position + 5]) + (uint32_t)(point_data[i + 63] << 8);
				if (input_p > TOUCH_FORCE_NUM)
					input_p = TOUCH_FORCE_NUM;
			} else {
				input_p = (uint32_t)(point_data[position + 5]);
			}
			if (input_p == 0)
				input_p = 1;
#endif

#if MT_PROTOCOL_B
			press_id[input_id - 1] = 1;
			input_mt_slot(ts->input_dev, input_id - 1);
			input_mt_report_slot_state(ts->input_dev, MT_TOOL_FINGER, true);
#else 
			input_report_abs(ts->input_dev, ABS_MT_TRACKING_ID, input_id - 1);
			input_report_key(ts->input_dev, BTN_TOUCH, 1);
#endif 

			input_report_abs(ts->input_dev, ABS_MT_POSITION_X, input_x);
			input_report_abs(ts->input_dev, ABS_MT_POSITION_Y, input_y);
			input_report_abs(ts->input_dev, ABS_MT_TOUCH_MAJOR, input_w);
			input_report_abs(ts->input_dev, ABS_MT_PRESSURE, input_p);

#if MT_PROTOCOL_B
#else 
			input_mt_sync(ts->input_dev);
#endif 

#ifdef HTC_FEATURE
			ts->report_points[input_id - 1].x = input_x;
			ts->report_points[input_id - 1].y = input_y;
			ts->report_points[input_id - 1].z = input_p;
			ts->report_points[input_id - 1].type = !!(point_data[position] & 0x04);
#endif

			finger_cnt++;
		}
	}

#if MT_PROTOCOL_B
	for (i = 0; i < ts->max_touch_num; i++) {
		if (press_id[i] != 1) {
			input_mt_slot(ts->input_dev, i);
			input_report_abs(ts->input_dev, ABS_MT_TOUCH_MAJOR, 0);
			input_report_abs(ts->input_dev, ABS_MT_PRESSURE, 0);
			input_mt_report_slot_state(ts->input_dev, MT_TOOL_FINGER, false);
		}
	}

#if !defined(HTC_FEATURE)
	input_report_key(ts->input_dev, BTN_TOUCH, (finger_cnt > 0));
#endif

#else 
	if (finger_cnt == 0) {
		input_report_key(ts->input_dev, BTN_TOUCH, 0);

		input_mt_sync(ts->input_dev);
	}
#endif 

#if TOUCH_KEY_NUM > 0
	if (point_data[61] == 0xF8) {
		for (i = 0; i < ts->max_button_num; i++) {
			input_report_key(ts->input_dev, touch_key_array[i], ((point_data[62] >> i) & 0x01));
		}
	} else {
		for (i = 0; i < ts->max_button_num; i++) {
			input_report_key(ts->input_dev, touch_key_array[i], 0);
		}
	}
#endif

	input_sync(ts->input_dev);
#ifdef HTC_FEATURE
	if (debug_mask & (TOUCH_KPI_LOG | TOUCH_BREAKDOWN_TIME)) {
		getnstimeofday(&ts->tp_sync_time);
#if 0 
		if (ts->report_points[i].y > 0)
			trace_clock_set_rate("tp_report", ts->report_points[i].y, -4);
#endif
	}

#ifdef HTC_HOPPING_DEBUG
	if ((point_data[63] <= HOPPINT_STATUS_MAX) && (point_data[64] <= HOPPINT_SEED_MAX)) {
		if ((point_data[63] != ts->report_noise.hopping_status) || (point_data[64] != ts->report_noise.hopping_seed)) {
			ts->report_noise.hopping_status = point_data[63];
			ts->report_noise.hopping_seed = point_data[64];
			NVT_LOG("HS=%d, Freq=%d\n", ts->report_noise.hopping_status, ts->report_noise.hopping_seed);
		}
	} else {
		NVT_LOG("Invalid HS, Freq value\n");
		ts->report_noise.hopping_status = -1;
		ts->report_noise.hopping_seed = -1;
	}
#endif

	if (debug_mask & TOUCH_BREAKDOWN_LOG)
		pr_info("[TP][KPI] %s: input_sync done\n", __func__);

	if (debug_mask & TOUCH_DOWN_UP_LOG) {
		for (i = 0; i < ts->max_touch_num; i++) {
			if (ts->report_points[i].press_status != press_id[i]) {
				if (press_id[i] == 1) { 
					NVT_LOG("Screen:%c[%02d]:%s, X=%d, Y=%d, Z=%d, HS=%d, Freq=%d\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Down",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							ts->report_noise.hopping_status,
							ts->report_noise.hopping_seed);
				} else { 
					NVT_LOG("Screen:%c[%02d]:%s, X=%d, Y=%d, Z=%d, HS=%d, Freq=%d\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Up",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							ts->report_noise.hopping_status,
							ts->report_noise.hopping_seed);
				}
				ts->report_points[i].press_status = press_id[i];
			}
		}
	} else if (debug_mask & TOUCH_KPI_LOG) {
		for (i = 0; i < ts->max_touch_num; i++) {
			if(ts->report_points[i].press_status != press_id[i]) {
				if (press_id[i] == 1) { 
					pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time:\t%ld.%06ld\tto\t%ld.%06ld\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Down",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							ts->tp_handler_time.tv_sec % 1000,
							ts->tp_handler_time.tv_nsec / 1000,
							ts->tp_sync_time.tv_sec % 1000,
							ts->tp_sync_time.tv_nsec / 1000);
				} else { 
					pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time:\t%ld.%06ld\tto\t%ld.%06ld\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Up",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							ts->tp_handler_time.tv_sec % 1000,
							ts->tp_handler_time.tv_nsec / 1000,
							ts->tp_sync_time.tv_sec % 1000,
							ts->tp_sync_time.tv_nsec / 1000);
				}
				ts->report_points[i].press_status = press_id[i];
			} else if (press_id[i] == 1)
				pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time:\t%ld.%06ld\tto\t%ld.%06ld\n",
						ts->report_points[i].type ? 'G':'F',
						i,
						"Move",
						ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
						ts->tp_handler_time.tv_sec % 1000,
						ts->tp_handler_time.tv_nsec / 1000,
						ts->tp_sync_time.tv_sec % 1000,
						ts->tp_sync_time.tv_nsec / 1000);
		}
	} else if (debug_mask & TOUCH_BREAKDOWN_TIME) {
		for (i = 0; i < ts->max_touch_num; i++) {
			if (ts->report_points[i].press_status != press_id[i]) {
				if (press_id[i] == 1) { 
					pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time=\t%4ld\tBUS:\t%4ld\tD\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Down",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							((ts->tp_sync_time.tv_sec * 1000000000 + ts->tp_sync_time.tv_nsec)
									- (ts->tp_handler_time.tv_sec * 1000000000 + ts->tp_handler_time.tv_nsec)) / 1000,
							((ts->tp_read_done_time.tv_sec * 1000000000 + ts->tp_read_done_time.tv_nsec)
									- (ts->tp_read_start_time.tv_sec * 1000000000 + ts->tp_read_start_time.tv_nsec)) / 1000);
				} else { 
					pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time=\t%4ld\tBUS:\t%4ld\tU\n",
							ts->report_points[i].type ? 'G':'F',
							i,
							"Up",
							ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
							((ts->tp_sync_time.tv_sec * 1000000000 + ts->tp_sync_time.tv_nsec)
									- (ts->tp_handler_time.tv_sec * 1000000000 + ts->tp_handler_time.tv_nsec)) / 1000,
							((ts->tp_read_done_time.tv_sec * 1000000000 + ts->tp_read_done_time.tv_nsec)
									- (ts->tp_read_start_time.tv_sec * 1000000000 + ts->tp_read_start_time.tv_nsec)) / 1000);
				}
				ts->report_points[i].press_status = press_id[i];
			} else if (press_id[i] == 1)
				pr_info("[TP][KPI] Screen:%c[%02d]:%s, X=%4d, Y=%4d, Z=%3d, time=\t%4ld\tBUS:\t%4ld\tM\n",
						ts->report_points[i].type ? 'G':'F',
						i,
						"Move",
						ts->report_points[i].x, ts->report_points[i].y, ts->report_points[i].z,
						((ts->tp_sync_time.tv_sec * 1000000000 + ts->tp_sync_time.tv_nsec)
								- (ts->tp_handler_time.tv_sec * 1000000000 + ts->tp_handler_time.tv_nsec)) / 1000,
						((ts->tp_read_done_time.tv_sec * 1000000000 + ts->tp_read_done_time.tv_nsec)
								- (ts->tp_read_start_time.tv_sec * 1000000000 + ts->tp_read_start_time.tv_nsec)) / 1000);
		}
	}
#endif 

XFER_ERROR:
#if !defined(HTC_FEATURE)
	enable_irq(ts->client->irq);
#endif

	mutex_unlock(&ts->lock);
}

static irqreturn_t nvt_ts_irq_handler(int32_t irq, void *dev_id)
{
#ifdef HTC_FEATURE
	if (debug_mask & (TOUCH_KPI_LOG | TOUCH_BREAKDOWN_TIME))
		getnstimeofday(&ts->tp_handler_time);
	if (debug_mask & TOUCH_BREAKDOWN_LOG)
		pr_info("[TP][KPI] %s: ++\n", __func__);
#else
	disable_irq_nosync(ts->client->irq);
#endif

#if WAKEUP_GESTURE
	if (bTouchIsAwake == 0) {
		wake_lock_timeout(&gestrue_wakelock, msecs_to_jiffies(5000));
	}
#endif

#ifdef HTC_FEATURE
	nvt_ts_input_report();
#else
	queue_work(nvt_wq, &ts->nvt_work);
#endif

	return IRQ_HANDLED;
}

static int8_t nvt_ts_check_chip_ver_trim(void)
{
	uint8_t buf[8] = {0};
	int32_t retry = 0;
	int32_t list = 0;
	int32_t i = 0;
	int32_t found_nvt_chip = 0;
	int32_t ret = -1;

	
	for (retry = 5; retry > 0; retry--) {
		nvt_bootloader_reset();
		nvt_sw_reset_idle();

		buf[0] = 0x00;
		buf[1] = 0x35;
		CTP_I2C_WRITE(ts->client, I2C_HW_Address, buf, 2);
		msleep(10);

		buf[0] = 0xFF;
		buf[1] = 0x01;
		buf[2] = 0xF6;
		CTP_I2C_WRITE(ts->client, I2C_BLDR_Address, buf, 3);

		buf[0] = 0x4E;
		buf[1] = 0x00;
		buf[2] = 0x00;
		buf[3] = 0x00;
		buf[4] = 0x00;
		buf[5] = 0x00;
		buf[6] = 0x00;
		CTP_I2C_READ(ts->client, I2C_BLDR_Address, buf, 7);
		NVT_LOG("buf[1]=0x%02X, buf[2]=0x%02X, buf[3]=0x%02X, buf[4]=0x%02X, buf[5]=0x%02X, buf[6]=0x%02X\n",
			buf[1], buf[2], buf[3], buf[4], buf[5], buf[6]);

		
		for (list = 0; list < (sizeof(trim_id_table) / sizeof(struct nvt_ts_trim_id_table)); list++) {
			found_nvt_chip = 0;

			
			for (i = 0; i < NVT_ID_BYTE_MAX; i++) {
				if (trim_id_table[list].mask[i]) {
					if (buf[i + 1] != trim_id_table[list].id[i])
						break;
				}
			}

			if (i == NVT_ID_BYTE_MAX) {
				found_nvt_chip = 1;
			}

			if (found_nvt_chip) {
				NVT_LOG("This is NVT touch IC\n");
				ts->mmap = trim_id_table[list].mmap;
				ts->carrier_system = trim_id_table[list].carrier_system;
				ret = 0;
				goto out;
			} else {
				ts->mmap = NULL;
				ret = -1;
			}
		}

		msleep(10);
	}

out:
	return ret;
}

#if defined(HTC_FEATURE) && defined(HTC_FEATURE_DISP_DSI_FUNC)
static void dsi_status_detect(int status);
static struct dsi_status_notifier dsi_event_notifier = {
	.name = "nvt_dsi_event_handler",
	.func = dsi_status_detect,
};
#endif

static int32_t nvt_ts_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int32_t ret = 0;
#if ((TOUCH_KEY_NUM > 0) || WAKEUP_GESTURE)
	int32_t retry = 0;
#endif
#ifdef HTC_FEATURE
	static char *htc_bootmode = NULL;

	htc_bootmode = htc_get_bootmode();
	NVT_LOG("%s: htc_bootmode = %s", __func__, htc_bootmode);
	if((strcmp(htc_bootmode, "offmode_charging") == 0) ||
			(strcmp(htc_bootmode, "charger") == 0) ||
			(strcmp(htc_bootmode, "recovery") == 0) ||
			(strcmp(htc_bootmode, "MFG_MODE_OFFMODE_CHARGING") == 0) ||
			(strcmp(htc_bootmode, "MFG_MODE_POWER_TEST") == 0) ||
			(strcmp(htc_bootmode, "MFG_MODE_RECOVERY") == 0)) {
		NVT_LOG("%s: --skip--", __func__);
		return 0;
	}

	NVT_LOG("%s: +++\n", __func__);

	if (get_tamper_sf() == 0) {
		debug_mask = TOUCH_DOWN_UP_LOG;
		NVT_LOG("%s: set debug_mask to %d\n", __func__, debug_mask);
	}
#else
	NVT_LOG("start\n");
#endif

	ts = kmalloc(sizeof(struct nvt_ts_data), GFP_KERNEL);
	if (ts == NULL) {
		NVT_ERR("failed to allocated memory for nvt ts data\n");
		return -ENOMEM;
	}

	ts->client = client;
	i2c_set_clientdata(client, ts);

	
	nvt_parse_dt(&client->dev);

#ifdef HTC_FEATURE
	memset(&ts->hub_tp_cfg, 0, sizeof(ts->hub_tp_cfg));

	
	ts->tp_pinctrl = devm_pinctrl_get(&client->dev);
	if (IS_ERR(ts->tp_pinctrl)) {
		if (PTR_ERR(ts->tp_pinctrl) == -EPROBE_DEFER)
			return -EPROBE_DEFER;

		NVT_LOG("Target does not use pinctrl\n");
		ts->tp_pinctrl = NULL;
	}

	if (ts->tp_pinctrl) {
		ret = novatek_pinctrl_configure(ts, true);
		if (ret) {
			NVT_ERR("cannot set ts pinctrl active state\n");
			goto err_check_functionality_failed;
		}
	}

	ts->report_points = kzalloc(sizeof(struct nvt_finger_info) * TOUCH_MAX_FINGER_NUM, GFP_KERNEL);
	if (gpio_is_valid(ts->power_gpio)) {
		ret = gpio_request_one(ts->power_gpio, GPIOF_OUT_INIT_HIGH, "NVT-pwr");
		if (ret)
			NVT_ERR("Failed to get NVT-pwr GPIO\n");
		gpio_set_value(ts->power_gpio, 1);
		NVT_LOG("set power-gpio(%d) to %d\n", ts->power_gpio,
				gpio_get_value(ts->power_gpio));
	} else
		NVT_ERR("power_gpio is invalid\n");

	if (gpio_is_valid(ts->switch_gpio)) {
		ret = gpio_request_one(ts->switch_gpio, GPIOF_OUT_INIT_LOW, "NVT-swh");
		if (ret)
			NVT_ERR("Failed to get NVT-swh GPIO\n");
		ts->tp_bus_sel_en = 1;
		switch_sensor_hub(TP_I2C_SEL_CPU);
		NVT_LOG("switch-gpio(%d) is %d\n", ts->switch_gpio,
				gpio_get_value(ts->switch_gpio));
	} else {
		ts->tp_bus_sel_en = 0;
		NVT_ERR("switch_gpio is invalid\n");
	}

	if (gpio_is_valid(ts->reset_gpio)) {
		ret = gpio_request_one(ts->reset_gpio, GPIOF_OUT_INIT_LOW, "NVT-rst");
		if (ret)
			NVT_ERR("Failed to get NVT-rst GPIO\n");
		NVT_LOG("reset-gpio(%d) is %d\n", ts->reset_gpio,
				gpio_get_value(ts->reset_gpio));
		nvt_sw_reset_idle();
		gpio_set_value(ts->reset_gpio, 1);
		NVT_LOG("reset-gpio(%d) is %d\n", ts->reset_gpio,
				gpio_get_value(ts->reset_gpio));
	} else
		NVT_ERR("reset_gpio is invalid\n");

#endif 

	
	ret = nvt_gpio_config(ts);
	if (ret) {
		NVT_ERR("gpio config error!\n");
		goto err_gpio_config_failed;
	}

	
	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C)) {
		NVT_ERR("i2c_check_functionality failed. (no I2C_FUNC_I2C)\n");
		ret = -ENODEV;
		goto err_check_functionality_failed;
	}

	
	msleep(10);

	
	ret = nvt_ts_check_chip_ver_trim();
	if (ret) {
		NVT_ERR("chip is not identified\n");
		ret = -EINVAL;
		goto err_chipvertrim_failed;
	}

#ifdef HTC_FEATURE
	atomic_set(&ts->firmware_updating, 0);
	ts->report_noise.hopping_status = -1;
	ts->report_noise.hopping_seed = -1;
	nvt_set_hopping_debug_mode(true);
#endif

	mutex_init(&ts->lock);

	mutex_lock(&ts->lock);
	nvt_bootloader_reset();
	nvt_check_fw_reset_state(RESET_STATE_INIT);
	nvt_get_fw_info();
	mutex_unlock(&ts->lock);

#if !defined(HTC_FEATURE)
	
	nvt_wq = create_workqueue("nvt_wq");
	if (!nvt_wq) {
		NVT_ERR("nvt_wq create workqueue failed\n");
		ret = -ENOMEM;
		goto err_create_nvt_wq_failed;
	}
	INIT_WORK(&ts->nvt_work, nvt_ts_work_func);
#endif

	
	ts->input_dev = input_allocate_device();
	if (ts->input_dev == NULL) {
		NVT_ERR("allocate input device failed\n");
		ret = -ENOMEM;
		goto err_input_dev_alloc_failed;
	}

	ts->max_touch_num = TOUCH_MAX_FINGER_NUM;

#if TOUCH_KEY_NUM > 0
	ts->max_button_num = TOUCH_KEY_NUM;
#endif

#ifdef HTC_FEATURE
	ts->int_trigger_type = INT_TRIGGER_TYPE | IRQF_ONESHOT;
#else
	ts->int_trigger_type = INT_TRIGGER_TYPE;
#endif

	
	ts->input_dev->evbit[0] = BIT_MASK(EV_SYN) | BIT_MASK(EV_KEY) | BIT_MASK(EV_ABS) ;
#if !defined(HTC_FEATURE)
	ts->input_dev->keybit[BIT_WORD(BTN_TOUCH)] = BIT_MASK(BTN_TOUCH);
#endif
	ts->input_dev->propbit[0] = BIT(INPUT_PROP_DIRECT);

#if MT_PROTOCOL_B
	input_mt_init_slots(ts->input_dev, ts->max_touch_num, 0);
#endif

	input_set_abs_params(ts->input_dev, ABS_MT_PRESSURE, 0, TOUCH_FORCE_NUM, 0, 0);    

#if TOUCH_MAX_FINGER_NUM > 1
	input_set_abs_params(ts->input_dev, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);    

	input_set_abs_params(ts->input_dev, ABS_MT_POSITION_X, 0, ts->abs_x_max, 0, 0);
	input_set_abs_params(ts->input_dev, ABS_MT_POSITION_Y, 0, ts->abs_y_max, 0, 0);
#if MT_PROTOCOL_B
	
#else
	input_set_abs_params(ts->input_dev, ABS_MT_TRACKING_ID, 0, ts->max_touch_num, 0, 0);
#endif 
#endif 

#if TOUCH_KEY_NUM > 0
	for (retry = 0; retry < ts->max_button_num; retry++) {
		input_set_capability(ts->input_dev, EV_KEY, touch_key_array[retry]);
	}
#endif

#if WAKEUP_GESTURE
	for (retry = 0; retry < (sizeof(gesture_key_array) / sizeof(gesture_key_array[0])); retry++) {
		input_set_capability(ts->input_dev, EV_KEY, gesture_key_array[retry]);
	}
	wake_lock_init(&gestrue_wakelock, WAKE_LOCK_SUSPEND, "poll-wake-lock");
#endif

	snprintf(ts->phys, sizeof(ts->phys), "input/ts"); 
	ts->input_dev->name = NVT_TS_NAME;
	ts->input_dev->phys = ts->phys;
	ts->input_dev->id.bustype = BUS_I2C;

	
	ret = input_register_device(ts->input_dev);
	if (ret) {
		NVT_ERR("register input device (%s) failed. ret=%d\n", ts->input_dev->name, ret);
		goto err_input_register_device_failed;
	}

	
	client->irq = gpio_to_irq(ts->irq_gpio);
	if (client->irq) {
		NVT_LOG("int_trigger_type=%d\n", ts->int_trigger_type);

#ifdef HTC_FEATURE
		ret = request_threaded_irq(client->irq, NULL, nvt_ts_irq_handler, ts->int_trigger_type,
				client->name, ts);
#elif WAKEUP_GESTURE
		ret = request_irq(client->irq, nvt_ts_irq_handler, ts->int_trigger_type | IRQF_NO_SUSPEND, client->name, ts);
#else
		ret = request_irq(client->irq, nvt_ts_irq_handler, ts->int_trigger_type, client->name, ts);
#endif
		if (ret != 0) {
			NVT_ERR("request irq failed. ret=%d\n", ret);
			goto err_int_request_failed;
		} else {
			disable_irq(client->irq);
#ifdef HTC_FEATURE
			ts->irq_enabled = false;
#endif
			NVT_LOG("request irq %d succeed\n", client->irq);
		}
	}

#if BOOT_UPDATE_FIRMWARE
#ifdef HTC_FEATURE
	if ((strcmp(htc_bootmode, "download")  == 0) ||
	    (strcmp(htc_bootmode, "RUU") == 0) ||
	    (strcmp(htc_bootmode, "offmode_charging") == 0) ||
	    (strcmp(htc_bootmode, "recovery") == 0)) {
	    NVT_LOG("skip firmware update since under %s mode.\n", htc_bootmode);
	} else
#endif
    {
		nvt_fwu_wq = create_singlethread_workqueue("nvt_fwu_wq");
		if (!nvt_fwu_wq) {
			NVT_ERR("nvt_fwu_wq create workqueue failed\n");
			ret = -ENOMEM;
			goto err_create_nvt_fwu_wq_failed;
		}
		INIT_DELAYED_WORK(&ts->nvt_fwu_work, Boot_Update_Firmware);
		
		queue_delayed_work(nvt_fwu_wq, &ts->nvt_fwu_work, msecs_to_jiffies(14000));
	}
#else
#ifdef HTC_FEATURE
	NVT_LOG("%s: BOOT_UPDATE_FIRMWARE is not enabled\n", __func__);
#endif
#endif

	
#if NVT_TOUCH_PROC
	ret = nvt_flash_proc_init();
	if (ret != 0) {
		NVT_ERR("nvt flash proc init failed. ret=%d\n", ret);
		goto err_init_NVT_ts;
	}
#endif

#if NVT_TOUCH_EXT_PROC
#ifdef HTC_FEATURE
	ret = nvt_extra_proc_init(ts);
#else
	ret = nvt_extra_proc_init();
#endif
	if (ret != 0) {
		NVT_ERR("nvt extra proc init failed. ret=%d\n", ret);
		goto err_init_NVT_ts;
	}
#endif

#if NVT_TOUCH_MP
	ret = nvt_mp_proc_init();
	if (ret != 0) {
		NVT_ERR("nvt mp proc init failed. ret=%d\n", ret);
		goto err_init_NVT_ts;
	}
#endif

#if defined(CONFIG_FB)
#if defined(HTC_FEATURE) && defined(HTC_FEATURE_DISP_DSI_FUNC)
	dsi_register_notifier(&dsi_event_notifier);
#endif

	ts->fb_notif.notifier_call = fb_notifier_callback;
	ret = fb_register_client(&ts->fb_notif);
	if(ret) {
		NVT_ERR("register fb_notifier failed. ret=%d\n", ret);
		goto err_register_fb_notif_failed;
	}
#elif defined(CONFIG_HAS_EARLYSUSPEND)
	ts->early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	ts->early_suspend.suspend = nvt_ts_early_suspend;
	ts->early_suspend.resume = nvt_ts_late_resume;
	ret = register_early_suspend(&ts->early_suspend);
	if(ret) {
		NVT_ERR("register early suspend failed. ret=%d\n", ret);
		goto err_register_early_suspend_failed;
	}
#endif

	bTouchIsAwake = 1;

#ifdef HTC_FEATURE
	nvt_set_irq_enable(true);
	NVT_LOG("%s: ---\n", __func__);
#else
	NVT_LOG("end\n");
	enable_irq(client->irq);
#endif
	return 0;

#if defined(CONFIG_FB)
err_register_fb_notif_failed:
#elif defined(CONFIG_HAS_EARLYSUSPEND)
err_register_early_suspend_failed:
#endif
#if (NVT_TOUCH_PROC || NVT_TOUCH_EXT_PROC || NVT_TOUCH_MP)
err_init_NVT_ts:
#endif
	free_irq(client->irq, ts);
#if BOOT_UPDATE_FIRMWARE
err_create_nvt_fwu_wq_failed:
#endif
err_int_request_failed:
err_input_register_device_failed:
	input_free_device(ts->input_dev);
err_input_dev_alloc_failed:
#if !defined(HTC_FEATURE)
err_create_nvt_wq_failed:
#endif
	mutex_destroy(&ts->lock);
err_chipvertrim_failed:
err_check_functionality_failed:
	gpio_free(ts->irq_gpio);
err_gpio_config_failed:
	i2c_set_clientdata(client, NULL);
	kfree(ts);
	return ret;
}

static int32_t nvt_ts_remove(struct i2c_client *client)
{
	

#if defined(CONFIG_FB)
	if (fb_unregister_client(&ts->fb_notif))
		NVT_ERR("Error occurred while unregistering fb_notifier.\n");
#elif defined(CONFIG_HAS_EARLYSUSPEND)
	unregister_early_suspend(&ts->early_suspend);
#endif

	mutex_destroy(&ts->lock);

	NVT_LOG("Removing driver...\n");

	free_irq(client->irq, ts);
	input_unregister_device(ts->input_dev);
	i2c_set_clientdata(client, NULL);
	kfree(ts);

	return 0;
}

#ifdef HTC_FEATURE
static void release_all_fingers(void)
{
	uint32_t i = 0;

	
	for (i = 0; i < ts->max_touch_num; i++) {
		input_mt_slot(ts->input_dev, i);
		input_report_abs(ts->input_dev, ABS_MT_TOUCH_MAJOR, 0);
		input_report_abs(ts->input_dev, ABS_MT_PRESSURE, 0);
		input_mt_report_slot_state(ts->input_dev, MT_TOOL_FINGER, 0);
	}
	input_sync(ts->input_dev);

	memset(ts->report_points, 0, sizeof(struct nvt_finger_info) * TOUCH_MAX_FINGER_NUM);

	NVT_LOG("Release touch\n");
}

void switch_sensor_hub(TP_I2C_SEL_PATH path)
{

	if(ts->tp_bus_sel_en == 0) {
		NVT_LOG("[SensorHub] Switch disabled\n");
		return;
	}

	if (gpio_is_valid(ts->switch_gpio)) {
		switch (path) {
		case TP_I2C_SEL_CPU:
			nvt_set_tp_config(TP_CFG_I2C_SWITCH, TP_I2C_SEL_CPU);
			gpio_direction_output(ts->switch_gpio, 0);
			NVT_LOG("[SensorHub] Switch touch i2c to CPU\n");
			break;
		case TP_I2C_SEL_MCU:
			gpio_direction_output(ts->switch_gpio, 1);
			NVT_LOG("[SensorHub] Switch touch i2c to MCU\n");
			nvt_set_tp_config(TP_CFG_I2C_SWITCH, TP_I2C_SEL_MCU);
			break;
		default:
			NVT_ERR("incorrect path %d\n", path);
			break;
		}
	}
	else
		NVT_ERR("invalid switch gpio %d\n", ts->switch_gpio);
}
#endif

#if !defined(HTC_FEATURE)
static int32_t nvt_ts_suspend(struct device *dev)
{
	uint8_t buf[4] = {0};
#if MT_PROTOCOL_B
	uint32_t i = 0;
#endif

	if (!bTouchIsAwake) {
		NVT_LOG("Touch is already suspend\n");
		return 0;
	}

	mutex_lock(&ts->lock);

	NVT_LOG("%s: +++\n", __func__);

	bTouchIsAwake = 0;

#if WAKEUP_GESTURE
	
	buf[0] = EVENT_MAP_HOST_CMD;
	buf[1] = 0x13;
#if 0 
	buf[2] = 0xFF;
	buf[3] = 0xFF;
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 4);
#else
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
#endif

	enable_irq_wake(ts->client->irq);

	NVT_LOG("Enabled touch wakeup gesture\n");

#else 
	disable_irq(ts->client->irq);

	
	buf[0] = EVENT_MAP_HOST_CMD;
	buf[1] = 0x11;
	CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
#endif 

	
#if MT_PROTOCOL_B
	for (i = 0; i < ts->max_touch_num; i++) {
		input_mt_slot(ts->input_dev, i);
		input_mt_report_slot_state(ts->input_dev, MT_TOOL_FINGER, 0);
	}
#endif
	input_report_key(ts->input_dev, BTN_TOUCH, 0);
#if !MT_PROTOCOL_B
	input_mt_sync(ts->input_dev);
#endif
	input_sync(ts->input_dev);

	msleep(50);

	mutex_unlock(&ts->lock);

	NVT_LOG("%s: ---\n", __func__);

	return 0;
}
#endif 

static int32_t nvt_ts_resume(struct device *dev)
{
	if (bTouchIsAwake) {
		NVT_LOG("Touch is already resume\n");
		return 0;
	}

	mutex_lock(&ts->lock);

	NVT_LOG("%s: +++\n", __func__);

	
	nvt_bootloader_reset();
	nvt_check_fw_reset_state(RESET_STATE_REK);

#ifdef HTC_FEATURE
	release_all_fingers();

	if (ts->hub_tp_cfg.glove)
		nvt_set_tp_config(TP_CFG_GLOVE_MODE, true);
	nvt_set_hopping_debug_mode(true);
#if WAKEUP_GESTURE
	nvt_set_irq_enable(true);
#endif
#endif 

#if !WAKEUP_GESTURE
	enable_irq(ts->client->irq);
#endif
	bTouchIsAwake = 1;

	mutex_unlock(&ts->lock);

	NVT_LOG("%s: ---\n", __func__);

	return 0;
}

#if defined(HTC_FEATURE) && defined(HTC_FEATURE_DISP_DSI_FUNC)
static void dsi_status_detect(int status)
{
	uint8_t buf[4] = {0};


	if (ts->hub_tp_cfg.tp_switch == TP_I2C_SEL_MCU) {
		NVT_ERR("%s: tp_switch is not correct %d, force to select CPU\n",
			__func__, ts->hub_tp_cfg.tp_switch);
		switch_sensor_hub(TP_I2C_SEL_CPU);
	}

	switch (status) {
	case LCM_EARLY_MIPI_OFF_CMD:
		NVT_LOG("%s: LCM_EARLY_MIPI_OFF_CMD\n", __func__);

		nvt_set_irq_enable(false);

		mutex_lock(&ts->lock);
		
		buf[0] = EVENT_MAP_HOST_CMD;
		buf[1] = 0x13;
		CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
		mutex_unlock(&ts->lock);

		msleep(20);
		NVT_LOG("Enabled touch wakeup gesture\n");
		break;
	case LCM_MIPI_OFF_CMD:
#if 0
		NVT_LOG("%s: LCM_MIPI_OFF_CMD\n", __func__);
		mutex_lock(&ts->lock);
		release_all_fingers();
		mutex_unlock(&ts->lock);
#endif
		break;
	case LCM_EARLY_POWERDOWN:
		NVT_LOG("%s: LCM_EARLY_POWERDOWN\n", __func__);
		msleep(120);

		mutex_lock(&ts->lock);
		
		buf[0] = EVENT_MAP_HOST_CMD;
		buf[1] = 0x1C;
		CTP_I2C_WRITE(ts->client, I2C_FW_Address, buf, 2);
		mutex_unlock(&ts->lock);

		msleep(20);
		NVT_LOG("Stop TP scanning\n");
		break;
	case LCM_POWERDOWN:
		NVT_LOG("%s: LCM_POWERDOWN\n", __func__);
		switch_sensor_hub(TP_I2C_SEL_MCU);
		break;
	default:
		NVT_ERR("%s: Upsupported status %d\n", __func__, status);
		break;
	};
}
#endif

#if defined(CONFIG_FB)
static int fb_notifier_callback(struct notifier_block *self, unsigned long event, void *data)
{
	struct fb_event *evdata = data;
	int *blank;
	struct nvt_ts_data *ts =
		container_of(self, struct nvt_ts_data, fb_notif);

#ifdef HTC_FEATURE
	NVT_LOG("%s: event 0x%lx\n", __func__, event);
#endif

	if (evdata && evdata->data && event == FB_EARLY_EVENT_BLANK) {
		blank = evdata->data;
		if (*blank == FB_BLANK_POWERDOWN) {
#ifdef HTC_FEATURE
			NVT_LOG("%s: FB_EARLY_EVENT_BLANK with FB_BLANK_POWERDOWN\n", __func__);
			if (bTouchIsAwake) {
				mutex_lock(&ts->lock);
				bTouchIsAwake = 0;
				mutex_unlock(&ts->lock);
			}
			nvt_set_tp_config(TP_CFG_LCD_MODE, LCD_MODE_U0);
#else
			nvt_ts_suspend(&ts->client->dev);
#endif 
		}
#ifdef HTC_FEATURE
		else if (*blank == FB_BLANK_UNBLANK) {
			NVT_LOG("%s: FB_EARLY_EVENT_BLANK with FB_BLANK_UNBLANK\n", __func__);
			switch_sensor_hub(TP_I2C_SEL_CPU);
			nvt_set_tp_config(TP_CFG_LCD_MODE, LCD_MODE_U3);
		}

#endif 
	} else if (evdata && evdata->data && event == FB_EVENT_BLANK) {
		blank = evdata->data;
		if (*blank == FB_BLANK_UNBLANK) {
			NVT_LOG("%s: FB_EVENT_BLANK with FB_BLANK_UNBLANK\n", __func__);
#ifdef CONFIG_NANOHUB_AOD
			if (ts->irq_enabled == false && bTouchIsAwake) {
				mutex_lock(&ts->lock);
				bTouchIsAwake = 0;
				mutex_unlock(&ts->lock);
			}
#endif
			nvt_ts_resume(&ts->client->dev);
		}
		else if (*blank == FB_BLANK_NORMAL) {
#ifdef CONFIG_NANOHUB_AOD
			NVT_LOG("%s: FB_EVENT_BLANK with FB_BLANK_NORMAL\n", __func__);
			if (bTouchIsAwake == 0) {
				switch_sensor_hub(TP_I2C_SEL_CPU);
				nvt_ts_resume(&ts->client->dev);
			}
			nvt_set_irq_enable(false);
			nvt_set_tp_config(TP_CFG_LCD_MODE, LCD_MODE_U2);
			switch_sensor_hub(TP_I2C_SEL_MCU);
#endif
		}
	}

	return 0;
}
#elif defined(CONFIG_HAS_EARLYSUSPEND)
static void nvt_ts_early_suspend(struct early_suspend *h)
{
	nvt_ts_suspend(ts->client, PMSG_SUSPEND);
}

static void nvt_ts_late_resume(struct early_suspend *h)
{
	nvt_ts_resume(ts->client);
}
#endif

#if 0
static const struct dev_pm_ops nvt_ts_dev_pm_ops = {
	.suspend = nvt_ts_suspend,
	.resume  = nvt_ts_resume,
};
#endif

static const struct i2c_device_id nvt_ts_id[] = {
	{ NVT_I2C_NAME, 0 },
	{ }
};

#ifdef CONFIG_OF
static struct of_device_id nvt_match_table[] = {
	{ .compatible = "novatek,NVT-ts",},
	{ },
};
#endif

static struct i2c_driver nvt_i2c_driver = {
	.probe		= nvt_ts_probe,
	.remove		= nvt_ts_remove,
	.id_table	= nvt_ts_id,
	.driver = {
		.name	= NVT_I2C_NAME,
		.owner	= THIS_MODULE,
#if 0
#ifdef CONFIG_PM
		.pm = &nvt_ts_dev_pm_ops,
#endif
#endif
#ifdef CONFIG_OF
		.of_match_table = nvt_match_table,
#endif
	},
};

#ifdef HTC_FEATURE
static void __init nvt_driver_init_async(void *unused, async_cookie_t cookie)
{
	NVT_LOG("%s: ++\n", __func__);
	
	if (i2c_add_driver(&nvt_i2c_driver))
		pr_err("%s: failed to add i2c driver", __func__);
	else
		NVT_LOG("%s: --\n", __func__);
	return;
}

static int32_t __init nvt_driver_init(void)
{
	NVT_LOG("%s: ++\n", __func__);
	async_schedule(nvt_driver_init_async, NULL);
	NVT_LOG("%s: --\n", __func__);

	return 0;
}
#else
static int32_t __init nvt_driver_init(void)
{
	int32_t ret = 0;

	NVT_LOG("%s: +++\n", __func__);
	
	ret = i2c_add_driver(&nvt_i2c_driver);
	if (ret) {
		pr_err("%s: failed to add i2c driver", __func__);
		goto err_driver;
	}

	NVT_LOG("%s: ---\n", __func__);

err_driver:
	return ret;
}
#endif

static void __exit nvt_driver_exit(void)
{
	i2c_del_driver(&nvt_i2c_driver);

#if !defined(HTC_FEATURE)
	if (nvt_wq)
		destroy_workqueue(nvt_wq);
#endif

#if BOOT_UPDATE_FIRMWARE
	if (nvt_fwu_wq)
		destroy_workqueue(nvt_fwu_wq);
#endif
}

late_initcall(nvt_driver_init);
module_exit(nvt_driver_exit);

MODULE_DESCRIPTION("Novatek Touchscreen Driver");
MODULE_LICENSE("GPL");
