/*
 * Copyright (C) 2010 - 2017 Novatek, Inc.
 *
 * $Revision: 15498 $
 * $Date: 2017-08-16 10:47:15 +0800 (週三, 16 八月 2017) $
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
#ifndef 	_LINUX_NVT_TOUCH_H
#define		_LINUX_NVT_TOUCH_H

#include <linux/i2c.h>
#include <linux/input.h>

#ifdef CONFIG_HAS_EARLYSUSPEND
#include <linux/earlysuspend.h>
#endif

#define NVT_DEBUG 0
#define HTC_FEATURE
#define HTC_FEATURE_DISP_DSI_FUNC

#ifdef HTC_FEATURE
#if 0
#include <trace/events/power.h>		
#endif
#include <linux/pinctrl/consumer.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/async.h>
#include <linux/htc_flags.h>
#include <linux/atomic.h>
#ifdef CONFIG_NANOHUB_TP_SWITCH
#include <linux/nanohub_htc.h>
#endif
#endif 

#define NVTTOUCH_INT_PIN 943


#define INT_TRIGGER_TYPE IRQ_TYPE_EDGE_RISING


#define NVT_I2C_NAME "NVT-ts"
#define I2C_BLDR_Address 0x01
#define I2C_FW_Address 0x01
#define I2C_HW_Address 0x62

#ifdef HTC_FEATURE
#define NVT_LOG(fmt, args...)    pr_info("[TP] " fmt, ##args)
#define NVT_ERR(fmt, args...)    pr_err("[TP][ERR] %s: " fmt, __func__, ##args)
#else	
#if NVT_DEBUG
#define NVT_LOG(fmt, args...)    pr_err("[%s] %s %d: " fmt, NVT_I2C_NAME, __func__, __LINE__, ##args)
#else
#define NVT_LOG(fmt, args...)    pr_info("[%s] %s %d: " fmt, NVT_I2C_NAME, __func__, __LINE__, ##args)
#endif
#define NVT_ERR(fmt, args...)    pr_err("[%s] %s %d: " fmt, NVT_I2C_NAME, __func__, __LINE__, ##args)
#endif	

#ifdef HTC_FEATURE
#define NVT_TS_NAME "nvt_touchscreen"
#else
#define NVT_TS_NAME "NVTCapacitiveTouchScreen"
#endif 

#define TOUCH_MAX_FINGER_NUM 10
#define TOUCH_KEY_NUM 0
#if TOUCH_KEY_NUM > 0
extern const uint16_t touch_key_array[TOUCH_KEY_NUM];
#endif
#define TOUCH_FORCE_NUM 1000

#define NVT_TOUCH_PROC 1
#define NVT_TOUCH_EXT_PROC 1
#define NVT_TOUCH_MP 1
#define MT_PROTOCOL_B 1
#define WAKEUP_GESTURE 1
#if WAKEUP_GESTURE
extern const uint16_t gesture_key_array[];
#endif
#define BOOT_UPDATE_FIRMWARE 1
#define BOOT_UPDATE_FIRMWARE_NAME "novatek_ts_fw.bin"

struct nvt_ts_mem_map {
	uint32_t EVENT_BUF_ADDR;
	uint32_t RAW_PIPE0_ADDR;
	uint32_t RAW_PIPE0_Q_ADDR;
	uint32_t RAW_PIPE1_ADDR;
	uint32_t RAW_PIPE1_Q_ADDR;
	uint32_t BASELINE_ADDR;
	uint32_t BASELINE_Q_ADDR;
	uint32_t BASELINE_BTN_ADDR;
	uint32_t BASELINE_BTN_Q_ADDR;
	uint32_t DIFF_PIPE0_ADDR;
	uint32_t DIFF_PIPE0_Q_ADDR;
	uint32_t DIFF_PIPE1_ADDR;
	uint32_t DIFF_PIPE1_Q_ADDR;
	uint32_t RAW_BTN_PIPE0_ADDR;
	uint32_t RAW_BTN_PIPE0_Q_ADDR;
	uint32_t RAW_BTN_PIPE1_ADDR;
	uint32_t RAW_BTN_PIPE1_Q_ADDR;
	uint32_t DIFF_BTN_PIPE0_ADDR;
	uint32_t DIFF_BTN_PIPE0_Q_ADDR;
	uint32_t DIFF_BTN_PIPE1_ADDR;
	uint32_t DIFF_BTN_PIPE1_Q_ADDR;
	uint32_t READ_FLASH_CHECKSUM_ADDR;
	uint32_t RW_FLASH_DATA_ADDR;
};

#ifdef HTC_FEATURE

#define HTC_HOPPING_DEBUG
#define HOPPINT_STATUS_MAX	3
#define HOPPINT_SEED_MAX	5

typedef enum {
	TP_I2C_SEL_CPU = 0,
	TP_I2C_SEL_MCU = 1
} TP_I2C_SEL_PATH;

typedef enum {
	TP_CFG_I2C_SWITCH = BIT(0),
	TP_CFG_GLOVE_MODE = BIT(1),
	TP_CFG_HALL_MODE = BIT(2),
	TP_CFG_SOLUTION = BIT(8),
	TP_CFG_LCD_MODE = BIT(16),
} TP_CFG_DATA_TYPE;

#ifndef CONFIG_NANOHUB_AOD
enum {
	LCD_MODE_U0 = 0,
	LCD_MODE_U1 = 0,
	LCD_MODE_U2 = 0,
	LCD_MODE_U3 = 0,
};
#endif

struct nanohub_touch_config {
	union {
		struct {
			uint8_t tp_switch : 1;	
			uint8_t glove : 1;		
			uint8_t hall_status : 1;
			uint8_t i2c_status : 1;	
			uint8_t reserved : 4;
		} __packed;
		struct {
			uint8_t status;
			uint8_t solution;
			uint8_t lcd_mode;
		} __packed;
		uint8_t data[3];
	};
};

struct nvt_finger_info {
	uint8_t press_status;
	int x;
	int y;
	int z;
	int type;
};

struct nvt_noise_info {
	int8_t hopping_status;
	int8_t hopping_seed;
};
#endif 

struct nvt_ts_data {
	struct i2c_client *client;
	struct input_dev *input_dev;
	struct work_struct nvt_work;
	struct delayed_work nvt_fwu_work;
	uint16_t addr;
	int8_t phys[32];
#if defined(CONFIG_FB)
	struct notifier_block fb_notif;
#elif defined(CONFIG_HAS_EARLYSUSPEND)
	struct early_suspend early_suspend;
#endif
	uint8_t fw_ver;
	uint8_t x_num;
	uint8_t y_num;
	uint16_t abs_x_max;
	uint16_t abs_y_max;
	uint8_t max_touch_num;
	uint8_t max_button_num;
	uint32_t int_trigger_type;
	int32_t irq_gpio;
	uint32_t irq_flags;
	int32_t reset_gpio;
	uint32_t reset_flags;
	struct mutex lock;
	const struct nvt_ts_mem_map *mmap;
	uint8_t carrier_system;
	uint16_t nvt_pid;
#ifdef HTC_FEATURE
	int32_t switch_gpio;
	uint32_t switch_flags;
	int32_t power_gpio;
	uint32_t power_flags;
	struct nvt_finger_info *report_points;
	struct nvt_noise_info report_noise;
	struct pinctrl *tp_pinctrl;
	bool tp_bus_sel_en;
	uint8_t support_glove;
	struct nanohub_touch_config hub_tp_cfg;
	uint8_t irq_enabled;
	atomic_t firmware_updating;
#define SHOW_INT_I2C_BUF		BIT(2)
#define TOUCH_DOWN_UP_LOG		BIT(3)	
#define TOUCH_KPI_LOG			BIT(4)	
#define TOUCH_BREAKDOWN_TIME		BIT(5)	
#define TOUCH_BREAKDOWN_LOG		BIT(6)	
	struct timespec tp_handler_time;
	struct timespec tp_read_start_time;
	struct timespec tp_read_done_time;
	struct timespec tp_sync_time;
#endif 
};

#if NVT_TOUCH_PROC
struct nvt_flash_data{
	rwlock_t lock;
	struct i2c_client *client;
};
#endif

typedef enum {
	RESET_STATE_INIT = 0xA0,
	RESET_STATE_REK,		
	RESET_STATE_REK_FINISH,	
	RESET_STATE_NORMAL_RUN,	
	RESET_STATE_MAX  = 0xAF
} RST_COMPLETE_STATE;

typedef enum {
    EVENT_MAP_HOST_CMD                      = 0x50,
    EVENT_MAP_HANDSHAKING_or_SUB_CMD_BYTE   = 0x51,
    EVENT_MAP_RESET_COMPLETE                = 0x60,
    EVENT_MAP_FWINFO                        = 0x78,
    EVENT_MAP_PROJECTID                     = 0x9A,
} I2C_EVENT_MAP;

extern struct nvt_ts_data *ts;

extern int32_t CTP_I2C_READ(struct i2c_client *client, uint16_t address, uint8_t *buf, uint16_t len);
extern int32_t CTP_I2C_WRITE(struct i2c_client *client, uint16_t address, uint8_t *buf, uint16_t len);
extern void nvt_bootloader_reset(void);
extern void nvt_sw_reset_idle(void);
extern int32_t nvt_check_fw_reset_state(RST_COMPLETE_STATE check_reset_state);
extern int32_t nvt_get_fw_info(void);
extern int32_t nvt_clear_fw_status(void);
extern int32_t nvt_check_fw_status(void);

#ifdef HTC_FEATURE
extern void nvt_set_tp_config(TP_CFG_DATA_TYPE cfg, uint8_t value);
extern void nvt_set_irq_enable(bool enable);
#ifdef CONFIG_NANOHUB_TP_SWITCH
extern void switch_sensor_hub(TP_I2C_SEL_PATH path);
#endif
#endif 

#endif 
