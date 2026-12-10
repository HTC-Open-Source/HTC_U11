/* include/asm/mach-msm/htc_acoustic_alsa.h
 *
 * Copyright (C) 2012 HTC Corporation.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/wakelock.h>
#include <linux/sched.h>
#include <linux/qdsp6v2/apr.h>
#include <sound/htc_audio_ioctl.h>

#ifndef _ARCH_ARM_MACH_MSM_HTC_ACOUSTIC_QCT_ALSA_H_
#define _ARCH_ARM_MACH_MSM_HTC_ACOUSTIC_QCT_ALSA_H_

#define ACOUSTIC_FTM_STRING_BTPCM_GPIO	("btpcm-gpio")
#define ACOUSTIC_FTM_STRING_BTPCM_PCM	("btpcm-pcm")
#define ACOUSTIC_FTM_STRING_BTPCM_SIM	("btpcm-sim")

#define AUD_AMP_SLAVE_ALL	0xffff

#define AUD_FTM_DEBUG (1)

enum HTC_FEATURE {
	HTC_Q6_EFFECT = 0,
	HTC_AUD_24BIT,
};

enum SPK_AMP_TYPE {
	SPK_AMP_RIGHT = 0,
	SPK_AMP_LEFT,
	SPK_AMP_MAX,
};

enum ACOU_AMP_CTRL {
	AMP_READ = 0,
	AMP_WRITE,
};

enum AMP_TYPE {
	AMP_HEADPONE = 0,
	AMP_SPEAKER,
	AMP_RECEIVER,
};

enum HS_NOTIFY_TYPE {
	HS_AMP_N = 0,
	HS_CODEC_N,
	HS_N_MAX,
};

enum AUD_FTM_BTPCM_MODE {
	AUD_FTM_BTPCM_MODE_PCM = 0,
	AUD_FTM_BTPCM_MODE_GPIO,
	AUD_FTM_BTPCM_MODE_SIM,
	AUD_FTM_BTPCM_MODE_CNT,
};

struct hw_component {
	const char *name;
	const unsigned int id;
};

struct amp_register_s {
	int (*aud_amp_f)(int, int);
	struct file_operations* fops;
};

struct amp_ctrl {
	enum ACOU_AMP_CTRL ctrl;
	enum AMP_TYPE type;
	unsigned short slave;
	unsigned int reg;
	unsigned int val;
};

struct acoustic_ops {
	void (*set_q6_effect)(int mode);
	int (*get_htc_revision)(void);
	int (*get_hw_component)(void);
	char* (*get_mid)(void);
	int (*enable_digital_mic)(void);
	int (*enable_24b_audio)(void);
	int (*get_q6_effect) (void);
#ifdef CONFIG_USE_AS_HS
	int (*msm_setparam)(htc_adsp_params_ioctl_t *ctrl);
	int (*get_headsetType)(void);
#endif
};

struct hs_notify_t {
	int used;
	void *private_data;
	int (*callback_f)(void*,int);
};

struct avcs_crash_params {
    struct apr_hdr  hdr;
    uint32_t crash_type;
};

struct aud_ftm_btpcm_func_t {
	
	int init;

	
	int sim;

	
	int (*gpio_config)(void *user_data, enum AUD_FTM_BTPCM_MODE mode);

	int (*gpio_read)(void *user_data, int *state);

	void *user_data;
};

void htc_acoustic_register_spk_version(void (*spk_func)(unsigned char*));
void htc_acoustic_register_ops(struct acoustic_ops *ops);
void htc_acoustic_register_hs_amp(int (*aud_hs_amp_f)(int, int), struct file_operations* ops);
int htc_acoustic_hs_amp_ctrl(int on, int dsp);
void htc_acoustic_register_spk_amp(enum SPK_AMP_TYPE type,int (*aud_spk_amp_f)(int, int), struct file_operations* ops);
int htc_acoustic_spk_amp_ctrl(enum SPK_AMP_TYPE type,int on, int dsp);
int htc_acoustic_query_feature(enum HTC_FEATURE feature);
void htc_acoustic_register_hs_notify(enum HS_NOTIFY_TYPE type, struct hs_notify_t *notify);

void aud_ftm_func_register(struct aud_ftm_btpcm_func_t *funcs);

struct amp_power_ops {
	void (*set_amp_power_enable)(bool enable);
};

void htc_amp_power_register_ops(struct amp_power_ops *ops);
void htc_amp_power_enable(bool enable);
uint32_t htc_aud_component_to_flag(const char* hw_s);
#endif

