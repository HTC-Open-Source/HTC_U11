/* Copyright (c) 2009-2013, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/debugfs.h>
#include <linux/iopoll.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/printk.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#if defined(CONFIG_MACH_DUMMY)
#include <linux/lm36274.h>
#endif
#if defined(CONFIG_MACH_HAY)
#include <linux/lp8556.h>
#include <linux/nt50358a.h>
#endif
#include <asm/debug_display.h>
#include "mdss_htc_util.h"
#include "mdss_dsi.h"
#include "mdss_fb.h"
#include "mdss_mdp.h"
#include "mdss_panel.h"

#define CABC_INDEX 0
#define FLASH_INDEX 1
#define BURST_INDEX 2
#define COLOR_TEMP_INDEX 3
#define COLOR_PROFILE_INDEX 4
#define BL_CALI_ENABLE_INDEX 5
#define RGB_CALI_ENABLE_INDEX 6

struct attribute_status htc_attr_stat[] = {
	{"cabc_level_ctl", 1, 1, 1},
	{"flash", 1, 1, 1},
	{"burst_switch", 0, 0, 0},
	{"color_temp_ctl", 0, 0, 0},
	{"color_profile_ctl", 0, 0, 0},
	{"bklt_cali_enable", 0, 0, 0},
	{"disp_cali_enable", 0, 0, 0},
};


static void dimming_do_work(struct work_struct *work);
static DECLARE_DELAYED_WORK(dimming_work, dimming_do_work);
static DEFINE_MUTEX(dimming_wq_lock);

struct msm_fb_data_type *mfd_instance;
#define DEBUG_BUF   2048
#define MIN_COUNT   9
#define DCS_MAX_CNT   128

static char debug_buf[DEBUG_BUF];
struct mdss_dsi_ctrl_pdata *ctrl_instance = NULL;
static char dcs_cmds[DCS_MAX_CNT];
static char *tmp;

static struct dsi_cmd_desc debug_cmd = {
	{DTYPE_DCS_LWRITE, 1, 0, 0, 1, 1}, dcs_cmds
};
static ssize_t dsi_cmd_write(
	struct file *file,
	const char __user *buff,
	size_t count,
	loff_t *ppos)
{
	u32 type, value;
	int cnt, i;
	struct dcs_cmd_req cmdreq;

	if (count >= sizeof(debug_buf) || count < MIN_COUNT)
		return -EFAULT;

	if (copy_from_user(debug_buf, buff, count))
		return -EFAULT;

	if (!ctrl_instance)
		return count;

	
	debug_buf[count] = 0;

	
	cnt = (count) / 3 - 1;
	debug_cmd.dchdr.dlen = cnt;

	
	sscanf(debug_buf, "%x", &type);

	if (type == DTYPE_DCS_LWRITE)
		debug_cmd.dchdr.dtype = DTYPE_DCS_LWRITE;
	else if (type == DTYPE_GEN_LWRITE)
		debug_cmd.dchdr.dtype = DTYPE_GEN_LWRITE;
	else
		return -EFAULT;

	PR_DISP_INFO("%s: cnt=%d, type=0x%x\n", __func__, cnt, type);

	
	for (i = 0; i < cnt; i++) {
		if (i >= DCS_MAX_CNT) {
			PR_DISP_INFO("%s: DCS command count over DCS_MAX_CNT, Skip these commands.\n", __func__);
			break;
		}
		tmp = debug_buf + (3 * (i + 1));
		sscanf(tmp, "%x", &value);
		dcs_cmds[i] = value;
		PR_DISP_INFO("%s: value=0x%x\n", __func__, dcs_cmds[i]);
	}

	memset(&cmdreq, 0, sizeof(cmdreq));
	cmdreq.cmds = &debug_cmd;
	cmdreq.cmds_cnt = 1;
	cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;

	mdss_dsi_cmdlist_put(ctrl_instance, &cmdreq);
	PR_DISP_INFO("%s %d\n", __func__, (int)count);
	return count;
}

static const struct file_operations dsi_cmd_fops = {
        .write = dsi_cmd_write,
};

static struct kobject *android_disp_kobj;
static char panel_name[MDSS_MAX_PANEL_LEN] = {0};
static ssize_t disp_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret = 0;
	ret = snprintf(buf, PAGE_SIZE, "%s\n", panel_name);
	return ret;
}
static DEVICE_ATTR(vendor, S_IRUGO, disp_vendor_show, NULL);

char *disp_vendor(void){
	return panel_name;
}
EXPORT_SYMBOL(disp_vendor);

void htc_panel_info(const char *panel)
{
	if (strcmp(&panel_name[0], "") != 0) {
		PR_DISP_INFO("%s: Created already!\n", __func__);
		return;
	}

	android_disp_kobj = kobject_create_and_add("android_display", NULL);
	if (!android_disp_kobj) {
		PR_DISP_ERR("%s: subsystem register failed\n", __func__);
		return ;
	}
	if (sysfs_create_file(android_disp_kobj, &dev_attr_vendor.attr)) {
		PR_DISP_ERR("Fail to create sysfs file (vendor)\n");
		return ;
	}
	strlcpy(panel_name, panel, MDSS_MAX_PANEL_LEN);
}

void htc_debugfs_init(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct dentry *dent = debugfs_create_dir("htc_debug", NULL);

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_instance = container_of(pdata, struct mdss_dsi_ctrl_pdata,
						panel_data);

	if (IS_ERR(dent)) {
		pr_err(KERN_ERR "%s(%d): debugfs_create_dir fail, error %ld\n",
			__FILE__, __LINE__, PTR_ERR(dent));
		return;
	}

	if (debugfs_create_file("dsi_cmd", 0644, dent, 0, &dsi_cmd_fops)
			== NULL) {
		pr_err(KERN_ERR "%s(%d): debugfs_create_file: index fail\n",
			__FILE__, __LINE__);
		return;
	}
	return;
}

#define RGB_MIN_COUNT   9
static struct calibration_gain aux_gain;

static ssize_t rgb_gain_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
	ssize_t ret =0;
	ret = scnprintf(buf, PAGE_SIZE, "%s%x\n%s%x\n%s%x\n", "GAIN_R=0x", aux_gain.R, "GAIN_G=0x",
				aux_gain.G, "GAIN_B=0x", aux_gain.B);
	return ret;
}

static ssize_t rgb_gain_store(struct device *dev, struct device_attribute *attr,
        const char *buf, size_t count)
{
	unsigned temp, temp1, temp2;

	if (count < RGB_MIN_COUNT)
		return -EFAULT;

	

	if (sscanf(buf, "%x %x %x ", &temp, &temp1, &temp2) != 3) {
		pr_err("%s sscanf buf fail\n",__func__);
	} else if (RGB_GAIN_CHECK(temp) && RGB_GAIN_CHECK(temp1) && RGB_GAIN_CHECK(temp2)) {
		aux_gain.R = temp;
		aux_gain.G = temp1;
		aux_gain.B = temp2;
		pr_info("%s %d, gain_r=%x, gain_g=%x, gain_b=%x\n", __func__, __LINE__,
			aux_gain.R, aux_gain.G, aux_gain.B);
	}

	return count;
}

static ssize_t bklt_gain_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
	ssize_t ret =0;
	ret = scnprintf(buf, PAGE_SIZE, "%s%d\n", "GAIN_BKLT=", aux_gain.BKL);
	return ret;
}

static ssize_t bklt_gain_store(struct device *dev, struct device_attribute *attr,
        const char *buf, size_t count)
{
	int temp = 0;

	if (sscanf(buf, "%d", &temp) != 1) {
		pr_err("%s sscanf buf fail\n",__func__);
	} else if (BRI_GAIN_CHECK(temp)) {
		aux_gain.BKL = temp;
		pr_info("%s %d, gain_bkl=%d\n", __func__, __LINE__,
			aux_gain.BKL);
	}

	return count;
}

static unsigned backlightvalue = 0;
static ssize_t camera_bl_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
	ssize_t ret =0;
	snprintf(buf, PAGE_SIZE,"%s%u\n", "BL_CAM_MIN=", backlightvalue);
	ret = strlen(buf) + 1;
	return ret;
}

static ssize_t attrs_show(struct device *dev,
        struct device_attribute *attr, char *buf)
{
	ssize_t ret = 0;
	int i;

	for (i = 0 ; i < ARRAY_SIZE(htc_attr_stat); i++) {
		if (strcmp(attr->attr.name, htc_attr_stat[i].title) == 0) {
			snprintf(buf, PAGE_SIZE,"%d\n", htc_attr_stat[i].cur_value);
		        ret = strlen(buf) + 1;
			break;
		}
	}
	return ret;
}


#define SLEEPMS_OFFSET(strlen) (strlen+1) 
#define CMDLEN_OFFSET(strlen)  (SLEEPMS_OFFSET(strlen)+sizeof(const __be32))
#define CMD_OFFSET(strlen)     (CMDLEN_OFFSET(strlen)+sizeof(const __be32))

static struct __dsi_cmd_map{
	char *cmdtype_str;
	int  cmdtype_strlen;
	int  dtype;
} dsi_cmd_map[] = {
	{ "DTYPE_DCS_WRITE", 0, DTYPE_DCS_WRITE },
	{ "DTYPE_DCS_WRITE1", 0, DTYPE_DCS_WRITE1 },
	{ "DTYPE_DCS_LWRITE", 0, DTYPE_DCS_LWRITE },
	{ "DTYPE_GEN_WRITE", 0, DTYPE_GEN_WRITE },
	{ "DTYPE_GEN_WRITE1", 0, DTYPE_GEN_WRITE1 },
	{ "DTYPE_GEN_WRITE2", 0, DTYPE_GEN_WRITE2 },
	{ "DTYPE_GEN_LWRITE", 0, DTYPE_GEN_LWRITE },
	{ NULL, 0, 0 }
};

int htc_mdss_dsi_parse_dcs_cmds(struct device_node *np,
		struct dsi_panel_cmds *pcmds, char *cmd_key, char *link_key)
{
	const char *data;
	int blen = 0, len = 0;
	char *buf;
	struct property *prop;
	struct dsi_ctrl_hdr *pdchdr;
	int i, cnt;
	int curcmdtype;

	i = 0;
	while(dsi_cmd_map[i].cmdtype_str){
		if(!dsi_cmd_map[i].cmdtype_strlen){
			dsi_cmd_map[i].cmdtype_strlen = strlen(dsi_cmd_map[i].cmdtype_str);
			pr_err("%s: parsing, key=%s/%d  [%d]\n", __func__,
				dsi_cmd_map[i].cmdtype_str, dsi_cmd_map[i].cmdtype_strlen, dsi_cmd_map[i].dtype );
		}
		i++;
	}

	prop = of_find_property( np, cmd_key, &len);
	if (!prop || !len || !(prop->length) || !(prop->value)) {
		pr_err("%s: failed, key=%s  [%d : %d : %pK]\n", __func__, cmd_key,
			len, (prop ? prop->length : -1), (prop ? prop->value : 0) );
		
		return -ENOMEM;
	}

	data = prop->value;
	blen = 0;
	cnt = 0;
	while(len > 0){
		curcmdtype = 0;
		while(dsi_cmd_map[curcmdtype].cmdtype_strlen){
			if( !strncmp( data,
						  dsi_cmd_map[curcmdtype].cmdtype_str,
						  dsi_cmd_map[curcmdtype].cmdtype_strlen ) &&
				data[dsi_cmd_map[curcmdtype].cmdtype_strlen] == '\0' )
				break;
			curcmdtype++;
		};
		if( !dsi_cmd_map[curcmdtype].cmdtype_strlen ) 
			break;

		i = be32_to_cpup((__be32 *)&data[CMDLEN_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen)]);
		blen += i;
		cnt++;

		data = data + CMD_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen) + i;
		len = len - CMD_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen) - i;
	}

	if(len || !cnt || !blen){
		pr_err("%s: failed, key[%s] : %d cmds, remain=%d bytes \n", __func__, cmd_key, cnt, len);
		return -ENOMEM;
	}

	i = (sizeof(char)*blen+sizeof(struct dsi_ctrl_hdr)*cnt);
	buf = kzalloc( i, GFP_KERNEL);
	if (!buf){
		pr_err("%s: create dsi ctrl oom failed \n", __func__);
		return -ENOMEM;
	}

	pcmds->cmds = kzalloc(cnt * sizeof(struct dsi_cmd_desc), GFP_KERNEL);
	if (!pcmds->cmds){
		pr_err("%s: create dsi commands oom failed \n", __func__);
		goto exit_free;
	}

	pcmds->cmd_cnt = cnt;
	pcmds->buf = buf;
	pcmds->blen = i;
	data = prop->value;
	for(i=0; i<cnt; i++){
		pdchdr = &pcmds->cmds[i].dchdr;

		curcmdtype = 0;
		while(dsi_cmd_map[curcmdtype].cmdtype_strlen){
			if( !strncmp( data,
						 dsi_cmd_map[curcmdtype].cmdtype_str,
						 dsi_cmd_map[curcmdtype].cmdtype_strlen ) &&
				data[dsi_cmd_map[curcmdtype].cmdtype_strlen] == '\0' ){
				pdchdr->dtype = dsi_cmd_map[curcmdtype].dtype;
				break;
			}
			curcmdtype ++;
		}

		pdchdr->last = 0x01;
		pdchdr->vc = 0x00;
		pdchdr->ack = 0x00;
		pdchdr->wait = be32_to_cpup((__be32 *)&data[SLEEPMS_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen)]) & 0xff;
		pdchdr->dlen = be32_to_cpup((__be32 *)&data[CMDLEN_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen)]);
		memcpy( buf, pdchdr, sizeof(struct dsi_ctrl_hdr) );
		buf += sizeof(struct dsi_ctrl_hdr);
		memcpy( buf, &data[CMD_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen)], pdchdr->dlen);
		pcmds->cmds[i].payload = buf;
		buf += pdchdr->dlen;
		data = data + CMD_OFFSET(dsi_cmd_map[curcmdtype].cmdtype_strlen) + pdchdr->dlen;
	}

	
	pcmds->link_state = DSI_LP_MODE;

	if (link_key) {
		data = of_get_property(np, link_key, NULL);
		if (data && !strcmp(data, "dsi_hs_mode"))
			pcmds->link_state = DSI_HS_MODE;
		else
			pcmds->link_state = DSI_LP_MODE;
	}
	pr_debug("%s: dcs_cmd=%x len=%d, cmd_cnt=%d link_state=%d\n", __func__,
		pcmds->buf[0], pcmds->blen, pcmds->cmd_cnt, pcmds->link_state);

	return 0;

exit_free:
	kfree(buf);
	return -ENOMEM;
}

static ssize_t attr_store(struct device *dev, struct device_attribute *attr,
        const char *buf, size_t count)
{
	unsigned long res;
	int rc, i;

	rc = strict_strtoul(buf, 10, &res);
	if (rc) {
		pr_err("invalid parameter, %s %d\n", buf, rc);
		count = -EINVAL;
		goto err_out;
	}

	
	if (strcmp(attr->attr.name, "bklt_cali_enable") == 0)
		res = 1;

	for (i = 0 ; i < ARRAY_SIZE(htc_attr_stat); i++) {
		if (strcmp(attr->attr.name, htc_attr_stat[i].title) == 0) {
			htc_attr_stat[i].req_value = res;
			break;
		}
	}
err_out:
	return count;
}

static ssize_t burst_store(struct device *dev, struct device_attribute *attr,
        const char *buf, size_t count)
{
	ssize_t retval = attr_store(dev, attr, buf, count);

	if(mfd_instance == NULL) {
		pr_info("skip htc_set_burst due to mfd is null\n");
		return -EPERM;
	}
	htc_set_burst(mfd_instance);
	return retval;
}

#if defined(CONFIG_MACH_DUMMY)
static ssize_t lm36274_reg_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	unsigned length = 0;
	uint8_t data;
	int i;

	length = scnprintf(buf, PAGE_SIZE, "LM36274 register dump:\n");
	for (i = 1; i < LM36274_REG_MAX; i++) {
		data = i;
		lm36274_read_bytes(i, &data);
		length +=scnprintf(buf + length, PAGE_SIZE -length,
				"reg = 0x%x, value = 0x%x\n", i, data);
	}

	return length;
}
#endif

#if defined(CONFIG_MACH_HAY)
static ssize_t lp8556_reg_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	unsigned length = 0;
	uint8_t data;
	int i;

	length = scnprintf(buf, PAGE_SIZE, "LP8556 register dump:\n");

	
	for (i = 0; i <= 4; i++) {
		data = i;
		lp8556_read_bytes(i, &data);
		length +=scnprintf(buf + length, PAGE_SIZE - length,
				"reg = 0x%x, value = 0x%x\n", i, data);
	}
	i = 0x10;
	data = i;
	lp8556_read_bytes(i, &data);
	length +=scnprintf(buf + length, PAGE_SIZE - length,
			"reg = 0x%x, value = 0x%x\n", i, data);
	i = 0x11;
	data = i;
	lp8556_read_bytes(i, &data);
	length +=scnprintf(buf + length, PAGE_SIZE - length,
			"reg = 0x%x, value = 0x%x\n", i, data);
	i = 0x16;
	data = i;
	lp8556_read_bytes(i, &data);
	length +=scnprintf(buf + length, PAGE_SIZE - length,
			"reg = 0x%x, value = 0x%x\n", i, data);

	
	i = 0x98;
	data = i;
	lp8556_read_bytes(i, &data);
	length +=scnprintf(buf + length, PAGE_SIZE - length,
			"EPROM = 0x%x, value = 0x%x\n", i, data);
	i = 0x9E;
	data = i;
	lp8556_read_bytes(i, &data);
	length +=scnprintf(buf + length, PAGE_SIZE - length,
			"EPROM = 0x%x, value = 0x%x\n", i, data);
	for (i = 0xA0; i <= 0xAF; i++) {
		data = i;
		lp8556_read_bytes(i, &data);
		length +=scnprintf(buf + length, PAGE_SIZE - length,
				"EPROM = 0x%x, value = 0x%x\n", i, data);
	}

	return length;
}

static ssize_t lp8556_reg_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned temp, temp1;

	if (count < 6)
		return -EFAULT;


	if (sscanf(buf, "%x %x ", &temp, &temp1) != 2)
		pr_err("%s sscanf buf fail\n",__func__);
	else
		lp8556_write_bytes(temp, temp1);

	return count;
}

static ssize_t lp8556_flash_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%d\n", lp8556_flash_get());
}

static ssize_t lp8556_flash_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	int duration = 0, current_ua = 0;

	if (sscanf(buf, "%d %d", &duration, &current_ua) < 1)
		pr_err("%s invalid parameters\n", __func__);
	else
		lp8556_flash_set(!!duration, duration, current_ua);

	return count;
}

static ssize_t nt50358a_reg_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	unsigned length = 0;
	uint8_t data;
	int i;

	length = scnprintf(buf, PAGE_SIZE, "NT50358A register dump:\n");

	
	for (i = 0; i <= 3; i++) {
		if (i != 2) {
			data = i;
			nt50358a_read_bytes(i, &data);
			length +=scnprintf(buf + length, PAGE_SIZE - length,
					"reg = 0x%x, value = 0x%x\n", i, data);
		}
	}

	return length;
}

static ssize_t nt50358a_reg_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned temp, temp1;

	if (count < 6)
		return -EFAULT;


	if (sscanf(buf, "%x %x ", &temp, &temp1) != 2)
		pr_err("%s sscanf buf fail\n",__func__);
	else
		nt50358a_write_bytes(temp, temp1);

	return count;
}
#endif

static DEVICE_ATTR(backlight_info, S_IRUGO, camera_bl_show, NULL);
static DEVICE_ATTR(cabc_level_ctl, S_IRUGO | S_IWUSR, attrs_show, attr_store);
static DEVICE_ATTR(burst_switch, S_IRUGO | S_IWUSR, attrs_show, burst_store);
static DEVICE_ATTR(color_temp_ctl, S_IRUGO | S_IWUSR, attrs_show, attr_store);
static DEVICE_ATTR(color_profile_ctl, S_IRUGO | S_IWUSR, attrs_show, attr_store);
#if defined(CONFIG_MACH_DUMMY)
static DEVICE_ATTR(lm36274_reg, S_IRUGO, lm36274_reg_show, NULL);
#endif
#if defined(CONFIG_MACH_HAY)
static DEVICE_ATTR(lp8556_reg, S_IRUGO | S_IWUSR, lp8556_reg_show, lp8556_reg_store);
static DEVICE_ATTR(lp8556_flash, S_IRUGO | S_IWUSR, lp8556_flash_show, lp8556_flash_store);
static DEVICE_ATTR(nt50358a_reg, S_IRUGO | S_IWUSR, nt50358a_reg_show, nt50358a_reg_store);
#endif
static DEVICE_ATTR(bklt_cali, S_IRUGO | S_IWUSR, bklt_gain_show, bklt_gain_store);
static DEVICE_ATTR(bklt_cali_enable, S_IRUGO | S_IWUSR, attrs_show, attr_store);
static DEVICE_ATTR(disp_cali, S_IRUGO | S_IWUSR, rgb_gain_show, rgb_gain_store);
static DEVICE_ATTR(disp_cali_enable, S_IRUGO | S_IWUSR, attrs_show, attr_store);
static struct attribute *htc_extend_attrs[] = {
	&dev_attr_backlight_info.attr,
	&dev_attr_cabc_level_ctl.attr,
	&dev_attr_burst_switch.attr,
	&dev_attr_color_temp_ctl.attr,
	&dev_attr_color_profile_ctl.attr,
#if defined(CONFIG_MACH_DUMMY)
	&dev_attr_lm36274_reg.attr,
#endif
#if defined(CONFIG_MACH_HAY)
	&dev_attr_lp8556_reg.attr,
	&dev_attr_lp8556_flash.attr,
	&dev_attr_nt50358a_reg.attr,
#endif
	&dev_attr_bklt_cali.attr,
	&dev_attr_bklt_cali_enable.attr,
	&dev_attr_disp_cali.attr,
	&dev_attr_disp_cali_enable.attr,
	NULL,
};

static struct attribute_group htc_extend_attr_group = {
	.attrs = htc_extend_attrs,
};

void htc_register_attrs(struct kobject *led_kobj, struct msm_fb_data_type *mfd)
{
	int rc;
	struct mdss_panel_data *pdata = dev_get_platdata(&mfd->pdev->dev);
	struct calibration_gain *gain = &(pdata->panel_info.cali_gain);

	rc = sysfs_create_group(led_kobj, &htc_extend_attr_group);
	if (rc)
		pr_err("sysfs group creation failed, rc=%d\n", rc);

	
	if (RGB_GAIN_CHECK(gain->R) && RGB_GAIN_CHECK(gain->G) && RGB_GAIN_CHECK(gain->B)) {
		aux_gain.R = gain->R;
		aux_gain.G = gain->G;
		aux_gain.B = gain->B;
	}

	
	if (BRI_GAIN_CHECK(gain->BKL))
		aux_gain.BKL = gain->BKL;

	return;
}

void htc_reset_status(void)
{
	int i;

	for (i = 0 ; i < ARRAY_SIZE(htc_attr_stat); i++) {
		htc_attr_stat[i].cur_value = htc_attr_stat[i].def_value;
	}
	
	mutex_lock(&dimming_wq_lock);
	cancel_delayed_work_sync(&dimming_work);
	mutex_unlock(&dimming_wq_lock);

	return;
}

void htc_register_camera_bkl(int level)
{
	backlightvalue = level;
}

void htc_set_cabc(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if ((htc_attr_stat[CABC_INDEX].req_value > 2) || (htc_attr_stat[CABC_INDEX].req_value < 0))
		return;

	if (!ctrl_pdata->cabc_off_cmds.cmds)
		return;

	if (!ctrl_pdata->cabc_ui_cmds.cmds)
		return;

	if (!ctrl_pdata->cabc_video_cmds.cmds)
		return;

	if (htc_attr_stat[CABC_INDEX].req_value == htc_attr_stat[CABC_INDEX].cur_value)
		return;

	if (htc_attr_stat[CABC_INDEX].req_value == 0) {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->cabc_off_cmds, CMD_REQ_COMMIT);
	} else if (htc_attr_stat[CABC_INDEX].req_value == 1) {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->cabc_ui_cmds, CMD_REQ_COMMIT);
	} else if (htc_attr_stat[CABC_INDEX].req_value == 2) {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->cabc_video_cmds, CMD_REQ_COMMIT);
	} else {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->cabc_ui_cmds, CMD_REQ_COMMIT);
	}

	htc_attr_stat[CABC_INDEX].cur_value = htc_attr_stat[CABC_INDEX].req_value;
	PR_DISP_INFO("%s cabc mode=%d\n", __func__, htc_attr_stat[CABC_INDEX].cur_value);
	return;
}

void htc_set_burst(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dcs_cmd_req cmdreq;
	static int burst_mode = 0;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (ctrl_pdata->burst_on_level == 0 || ctrl_pdata->burst_off_level == 0)
		return;

	if (htc_attr_stat[BURST_INDEX].req_value < 0)
		return;

	if (!ctrl_pdata->burst_off_cmds.cmds)
		return;

	if (!ctrl_pdata->burst_on_cmds.cmds)
		return;

	if (htc_attr_stat[BURST_INDEX].req_value == htc_attr_stat[BURST_INDEX].cur_value)
		return;

	if(burst_mode == 1 && htc_attr_stat[BURST_INDEX].req_value <= ctrl_pdata->burst_off_level) {
		burst_mode = 0;
	} else if (burst_mode == 0 && htc_attr_stat[BURST_INDEX].req_value >= ctrl_pdata->burst_on_level){
		burst_mode = 1;
	} else {
		htc_attr_stat[BURST_INDEX].cur_value = htc_attr_stat[BURST_INDEX].req_value;
		return;
	}

	if(!mdss_fb_is_power_on(mfd))
		return;

	memset(&cmdreq, 0, sizeof(cmdreq));

	if (burst_mode) {
		cmdreq.cmds = ctrl_pdata->burst_on_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->burst_on_cmds.cmd_cnt;
	} else {
		cmdreq.cmds = ctrl_pdata->burst_off_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->burst_off_cmds.cmd_cnt;
	}

	cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;

	mutex_lock(&mfd->bl_lock);
	mdss_dsi_cmdlist_put(ctrl_pdata, &cmdreq);
	mutex_unlock(&mfd->bl_lock);

	htc_attr_stat[BURST_INDEX].cur_value = htc_attr_stat[BURST_INDEX].req_value;
	PR_DISP_INFO("%s burst mode=%d\n", __func__, htc_attr_stat[BURST_INDEX].cur_value);
	return;
}

static void dimming_do_work(struct work_struct *work)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dcs_cmd_req cmdreq;

	pdata = dev_get_platdata(&mfd_instance->pdev->dev);

	
	if (mfd_instance->bl_level == 0) {
		mutex_lock(&mfd_instance->bl_lock);
		MDSS_BRIGHT_TO_BL(mfd_instance->bl_level, DEFAULT_BRIGHTNESS,
			mfd_instance->panel_info->bl_max, MDSS_MAX_BL_BRIGHTNESS);

		pdata->set_backlight(pdata, mfd_instance->bl_level);
		mfd_instance->bl_level_scaled = mfd_instance->bl_level;
		mfd_instance->allow_bl_update = 1;
		mutex_unlock(&mfd_instance->bl_lock);
		PR_DISP_INFO("%s set default backlight!\n", __func__);
	}

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	memset(&cmdreq, 0, sizeof(cmdreq));

	cmdreq.cmds = ctrl_pdata->dimming_on_cmds.cmds;
	cmdreq.cmds_cnt = ctrl_pdata->dimming_on_cmds.cmd_cnt;
	cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;

	mdss_dsi_cmdlist_put(ctrl_pdata, &cmdreq);

	PR_DISP_INFO("dimming on\n");
}

void htc_dimming_on(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (!ctrl_pdata->dimming_on_cmds.cmds)
		return;

	mfd_instance = mfd;
	mutex_lock(&dimming_wq_lock);
	schedule_delayed_work(&dimming_work, msecs_to_jiffies(1000));
	mutex_unlock(&dimming_wq_lock);

	return;
}

void htc_dimming_switch(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dcs_cmd_req cmdreq;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (!ctrl_pdata->dimming_switch_cmds.cmds || !ctrl_pdata->dimming_off_cmds.cmds)
		return;

	memset(&cmdreq, 0, sizeof(cmdreq));

	if (pdata->panel_info.first_power_on) {
		cmdreq.cmds = ctrl_pdata->dimming_switch_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->dimming_switch_cmds.cmd_cnt;
	} else {
		cmdreq.cmds = ctrl_pdata->dimming_off_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->dimming_off_cmds.cmd_cnt;
	}

	cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
	cmdreq.rlen = 0;
	cmdreq.cb = NULL;
	mdss_dsi_cmdlist_put(ctrl_pdata, &cmdreq);

	PR_DISP_INFO("dimming switch\n");
	return;
}
#if 0
#define HUE_MAX   4096
void htc_set_pp_pa(struct mdss_mdp_ctl *ctl)
{
	struct mdss_data_type *mdata;
	struct mdss_mdp_mixer *mixer;
	u32 opmode;
	char __iomem *base;

	
	if (htc_mdss_pp_pa[HUE_INDEX].req_value == htc_mdss_pp_pa[HUE_INDEX].cur_value)
		return;

	if (htc_mdss_pp_pa[HUE_INDEX].req_value >= HUE_MAX)
		return;

	mdata = mdss_mdp_get_mdata();
	mixer = mdata->mixer_intf;
	base = mixer->dspp_base;

	mdss_mdp_clk_ctrl(MDP_BLOCK_POWER_ON);

	
	writel_relaxed(htc_mdss_pp_pa[HUE_INDEX].req_value, base + MDSS_MDP_REG_DSPP_PA_BASE);

	
	opmode = readl_relaxed(base);
	opmode |= MDSS_MDP_DSPP_OP_PA_EN | MDSS_MDP_DSPP_OP_PA_HUE_MASK; 
	writel_relaxed(opmode, base + MDSS_MDP_REG_DSPP_OP_MODE);

	ctl->flush_bits |= BIT(13);
	wmb();

	mdss_mdp_clk_ctrl(MDP_BLOCK_POWER_OFF);

	htc_mdss_pp_pa[HUE_INDEX].cur_value = htc_mdss_pp_pa[HUE_INDEX].req_value;

	PR_DISP_INFO("%s pp_hue = 0x%x\n", __func__, htc_mdss_pp_pa[HUE_INDEX].req_value);
}
extern struct mdss_dsi_pwrctrl pwrctrl_pdata;

void htc_bkl_ctrl(struct msm_fb_data_type *mfd,int enable)
{
	struct mdss_panel_data *pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);
	if(pwrctrl_pdata.bkl_config)
		pwrctrl_pdata.bkl_config(pdata, enable);

	return;
}
#endif

void htc_enable_backlight_when_flashlight(int enable)
{
	int i;
	for (i = 0 ; i < ARRAY_SIZE(htc_attr_stat); i++) {
		if (strcmp("flash", htc_attr_stat[i].title) == 0) {
			htc_attr_stat[i].req_value = enable;
			break;
		}
	}
}

void htc_set_enable_backlight_when_flashlight(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dcs_cmd_req cmdreq;
	int enable;

	if (htc_attr_stat[FLASH_INDEX].req_value == htc_attr_stat[FLASH_INDEX].cur_value)
		return;
	enable = htc_attr_stat[FLASH_INDEX].req_value;

	pdata = dev_get_platdata(&mfd->pdev->dev);
	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);
	if(enable){
		
		mutex_lock(&mfd->bl_lock);
		pdata->set_backlight(pdata, mfd->bl_level_scaled);
		mutex_unlock(&mfd->bl_lock);
		PR_DISP_INFO("%s restore backlight!\n", __func__);

		
		memset(&cmdreq, 0, sizeof(cmdreq));

		cmdreq.cmds = ctrl_pdata->dimming_on_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->dimming_on_cmds.cmd_cnt;
		cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
		cmdreq.rlen = 0;
		cmdreq.cb = NULL;

		mdss_dsi_cmdlist_put(ctrl_pdata, &cmdreq);

		PR_DISP_INFO("dimming on\n");
	}else{
		
		memset(&cmdreq, 0, sizeof(cmdreq));

		cmdreq.cmds = ctrl_pdata->dimming_off_cmds.cmds;
		cmdreq.cmds_cnt = ctrl_pdata->dimming_off_cmds.cmd_cnt;
		cmdreq.flags = CMD_REQ_COMMIT | CMD_CLK_CTRL;
		cmdreq.rlen = 0;
		cmdreq.cb = NULL;

		mdss_dsi_cmdlist_put(ctrl_pdata, &cmdreq);
		PR_DISP_INFO("dimming off\n");

		
		mutex_lock(&mfd->bl_lock);
		pdata->set_backlight(pdata, 0);
		mutex_unlock(&mfd->bl_lock);
		PR_DISP_INFO("%s set backlight off!\n", __func__);
	}
	htc_attr_stat[FLASH_INDEX].cur_value = htc_attr_stat[FLASH_INDEX].req_value;
}

int shrink_pwm(struct msm_fb_data_type *mfd, int val)
{
	struct mdss_panel_data *pdata = NULL;
	struct mdss_dsi_ctrl_pdata *ctrl = NULL;
	unsigned int shrink_br = BRI_SETTING_DEF;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl = container_of(pdata, struct mdss_dsi_ctrl_pdata,
				panel_data);

	if (val <= 0) {
		shrink_br = 0;
	} else if (val > 0 && (val < BRI_SETTING_MIN)) {
		shrink_br = ctrl->pwm_min;
	} else if ((val >= BRI_SETTING_MIN) && (val <= BRI_SETTING_DEF)) {
		shrink_br = (val - BRI_SETTING_MIN) * (ctrl->pwm_default - ctrl->pwm_min) /
				(BRI_SETTING_DEF - BRI_SETTING_MIN) + ctrl->pwm_min;
	} else if (val > BRI_SETTING_DEF && val <= BRI_SETTING_MAX) {
		shrink_br = (val - BRI_SETTING_DEF) * (ctrl->pwm_max - ctrl->pwm_default) /
				(BRI_SETTING_MAX - BRI_SETTING_DEF) + ctrl->pwm_default;
	} else if (val > BRI_SETTING_MAX)
		shrink_br = ctrl->pwm_max;

	PR_DISP_INFO("brightness orig=%d, transformed=%d\n", val, shrink_br);

	return shrink_br;
}

int backlight_transfer(int val, struct mdss_panel_info *panel_info, bool brightness_to_bl)
{
	unsigned int result;
	int index = 0;
	u16 *val_table;
	u16 *ret_table;
	struct htc_backlight1_table *brt_bl_table = &panel_info->brt_bl_table;
	int size = brt_bl_table->size;

	
	if (!size || !brt_bl_table->brt_data || !brt_bl_table->bl_data)
		return -ENOENT;

	if (brightness_to_bl) {
		val_table = brt_bl_table->brt_data;
		ret_table = brt_bl_table->bl_data;
	} else {
		val_table = brt_bl_table->bl_data;
		ret_table = brt_bl_table->brt_data;
	}

	if (val <= 0) {
		result = 0;
	} else if (val < val_table[0]) {
		
		result = ret_table[0];
	} else if (val >= val_table[size - 1]) {
		
		result = ret_table[size - 1];
	} else {
		
		result = val;
		for (index = 0; index < size - 1; index++) {
			if (val >= val_table[index] && val <= val_table[index + 1]) {
				int x0 = val_table[index];
				int y0 = ret_table[index];
				int x1 = val_table[index + 1];
				int y1 = ret_table[index + 1];

				if (x0 == x1)
					result = y0;
				else
					result = y0 + (y1 - y0) * (val - x0) / (x1 - x0);

				break;
			}
		}
	}

	pr_info("[DISP] %s: %d => %d (cali = %d)\n",
		(brightness_to_bl ? "brightness to bl" : "bl to brightness"),
		val, result, brt_bl_table->apply_cali);

	return result;
}

void htc_set_color_temp(struct msm_fb_data_type *mfd, bool force)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	int req_mode = 0;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (!ctrl_pdata->color_temp_cnt)
		return;

	if (htc_attr_stat[COLOR_TEMP_INDEX].req_value >= ctrl_pdata->color_temp_cnt)
		return;

	if (!force && (htc_attr_stat[COLOR_TEMP_INDEX].req_value == htc_attr_stat[COLOR_TEMP_INDEX].cur_value))
		return;


	req_mode = htc_attr_stat[COLOR_TEMP_INDEX].req_value;
	mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->color_temp_cmds[req_mode], CMD_REQ_COMMIT);

	htc_attr_stat[COLOR_TEMP_INDEX].cur_value = htc_attr_stat[COLOR_TEMP_INDEX].req_value;
	pr_info("%s: color temp mode=%d\n", __func__, htc_attr_stat[COLOR_TEMP_INDEX].cur_value);
	return;
}

void htc_set_color_profile(struct msm_fb_data_type *mfd, bool force)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (!ctrl_pdata->color_default_cmds.cmd_cnt || !ctrl_pdata->color_srgb_cmds.cmd_cnt)
		return;

	if ((htc_attr_stat[COLOR_PROFILE_INDEX].req_value >= MAX_MODE) || (htc_attr_stat[COLOR_PROFILE_INDEX].req_value < DEFAULT_MODE))
		return;

	if (!force && (htc_attr_stat[COLOR_PROFILE_INDEX].req_value == htc_attr_stat[COLOR_PROFILE_INDEX].cur_value))
		return;

	if (htc_attr_stat[COLOR_PROFILE_INDEX].req_value == SRGB_MODE) {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->color_srgb_cmds, CMD_REQ_COMMIT);
	} else {
		mdss_dsi_panel_cmds_send(ctrl_pdata, &ctrl_pdata->color_default_cmds, CMD_REQ_COMMIT);
	}

	htc_attr_stat[COLOR_PROFILE_INDEX].cur_value = htc_attr_stat[COLOR_PROFILE_INDEX].req_value;
	pr_info("%s: color profile mode=%d\n", __func__, htc_attr_stat[COLOR_PROFILE_INDEX].cur_value);
	return;
}

void htc_set_color_temp_default(struct msm_fb_data_type *mfd) {

	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	if (!ctrl_pdata || !ctrl_pdata->color_temp_cnt)
		return;

	htc_attr_stat[COLOR_TEMP_INDEX].req_value = ctrl_pdata->color_temp_default;
	htc_attr_stat[COLOR_TEMP_INDEX].cur_value = ctrl_pdata->color_temp_default;
	htc_attr_stat[COLOR_TEMP_INDEX].def_value = ctrl_pdata->color_temp_default;
	pr_info("%s: Value =%d\n", __func__, htc_attr_stat[COLOR_TEMP_INDEX].def_value);

}

static DEFINE_MUTEX(dsi_notify_sem);
int dsi_register_notifier(struct dsi_status_notifier *notifier)
{
	if (!notifier || !notifier->name || !notifier->func) {
		pr_err("%s: invalid parameter\n",__func__);
		return -EINVAL;
	}

	mutex_lock(&dsi_notify_sem);
	list_add(&notifier->dsi_notifier_link,
		&g_dsi_notifier_list);
	mutex_unlock(&dsi_notify_sem);
	return 0;
}
EXPORT_SYMBOL(dsi_register_notifier);

void send_dsi_status_notify(int status)
{
	static struct dsi_status_notifier *dsi_notifier;

	mutex_lock(&dsi_notify_sem);
	list_for_each_entry(dsi_notifier,
		&g_dsi_notifier_list,
		dsi_notifier_link) {
		dsi_notifier->func(status);
	}
	mutex_unlock(&dsi_notify_sem);

	pr_info("%s: status=%d\n",__func__, status);
}

void htc_update_bl_cali_data(struct msm_fb_data_type *mfd)
{
	struct mdss_panel_data *pdata;
	struct calibration_gain *gain = NULL;
	struct mdss_panel_info *panel_info = mfd->panel_info;
	struct htc_backlight1_table *brt_bl_table = &panel_info->brt_bl_table;
	int size = brt_bl_table->size;
	int bl_lvl = 0;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	gain = &(pdata->panel_info.cali_gain);

	if (htc_attr_stat[BL_CALI_ENABLE_INDEX].cur_value == htc_attr_stat[BL_CALI_ENABLE_INDEX].req_value)
		return;

	htc_attr_stat[BL_CALI_ENABLE_INDEX].cur_value = htc_attr_stat[BL_CALI_ENABLE_INDEX].req_value;

	
	if ((aux_gain.BKL != gain->BKL)) {
		gain->BKL = aux_gain.BKL;
		pr_info("%s change bkl calibration value, bkl=%d\n", __func__, gain->BKL);
	}

	if (!BRI_GAIN_CHECK(gain->BKL)) {
		pr_info("%s bkl=%d out of range\n", __func__, gain->BKL);
		return;
	}

	brt_bl_table->apply_cali = htc_attr_stat[BL_CALI_ENABLE_INDEX].cur_value;

	
	kfree(brt_bl_table->bl_data);
	brt_bl_table->bl_data = kzalloc(size * sizeof(u16), GFP_KERNEL);
	if (!brt_bl_table->bl_data) {
		pr_err("unable to allocate memory for bl_data\n");
		return;
	}
	memcpy(brt_bl_table->bl_data, brt_bl_table->bl_data_raw, size * sizeof(u16));

	
	if (brt_bl_table->apply_cali) {
		u16 *bl_data_raw;
		u16 tmp_cali_value = 0;

		
		if (!size || size < 2 || !brt_bl_table->brt_data || !brt_bl_table->bl_data)
			return;

		bl_data_raw = brt_bl_table->bl_data_raw;

		
		tmp_cali_value = BACKLIGHT_CALI(bl_data_raw[0], gain->BKL);
		brt_bl_table->bl_data[0] = VALID_CALI_BKLT(tmp_cali_value,
						0, bl_data_raw[1]);
		tmp_cali_value = BACKLIGHT_CALI(bl_data_raw[1], gain->BKL);
		brt_bl_table->bl_data[1] = VALID_CALI_BKLT(tmp_cali_value,
						bl_data_raw[0], bl_data_raw[2]);
		tmp_cali_value = BACKLIGHT_CALI(bl_data_raw[size - 1], gain->BKL);
		brt_bl_table->bl_data[size - 1] = VALID_CALI_BKLT(tmp_cali_value,
							bl_data_raw[size - 2], panel_info->bl_max);

		pr_info("%s update brt_bl_table min: %d->%d, default: %d->%d, max: %d->%d\n",
			__func__,
			bl_data_raw[0], brt_bl_table->bl_data[0],
			bl_data_raw[1], brt_bl_table->bl_data[1],
			bl_data_raw[size - 1], brt_bl_table->bl_data[size - 1]);

		
		if (panel_info->burst_bl_value_raw) {
			panel_info->burst_bl_value = BACKLIGHT_CALI(panel_info->burst_bl_value_raw,
								gain->BKL);
			pr_info("%s update burst_bl_value: %d->%d\n", __func__,
				panel_info->burst_bl_value_raw, panel_info->burst_bl_value);
		}
	}

	if (mfd->bl_level && mfd->last_bri1) {
		bl_lvl = backlight_transfer(mfd->last_bri1, mfd->panel_info, true);

		
		if (bl_lvl) {
			mfd->allow_bl_update = false;
			mfd->unset_bl_level = bl_lvl;
		}
	}

	pr_info("%s bl_cali=%d, unset_bl_level=%d\n", __func__,
		gain->BKL, mfd->unset_bl_level);
}

void htc_update_rgb_cali_data(struct msm_fb_data_type *mfd, struct mdp_pcc_cfg_data *config)
{
	struct mdss_panel_data *pdata;
	struct calibration_gain *gain = NULL;

	pdata = dev_get_platdata(&mfd->pdev->dev);
	gain = &(pdata->panel_info.cali_gain);

	htc_attr_stat[RGB_CALI_ENABLE_INDEX].cur_value = htc_attr_stat[RGB_CALI_ENABLE_INDEX].req_value;

	
	if ((aux_gain.R != gain->R) || (aux_gain.G != gain->G) || (aux_gain.B != gain->B)) {
		pr_info("%s RGB(0x%x 0x%x 0x%x) -> RGB(0x%x 0x%x 0x%x)\n", __func__,
			gain->R, gain->G, gain->B,
			aux_gain.R, aux_gain.G, aux_gain.B);

		gain->R = aux_gain.R;
		gain->G = aux_gain.G;
		gain->B = aux_gain.B;
	}

	if (!RGB_GAIN_CHECK(gain->R) || !RGB_GAIN_CHECK(gain->G) || !RGB_GAIN_CHECK(gain->B)) {
		pr_info("%s RGB(0x%x, 0x%x, 0x%x) out of range\n", __func__,
			gain->R, gain->G, gain->B);

		return;
	}

	
	if (htc_attr_stat[RGB_CALI_ENABLE_INDEX].cur_value) {
		config->r.r = RGB_CALIBRATION(config->r.r, gain->R);
		config->g.g = RGB_CALIBRATION(config->g.g, gain->G);
		config->b.b = RGB_CALIBRATION(config->b.b, gain->B);

		pr_info("%s apply calibration value, RGB(0x%x, 0x%x, 0x%x) \n",
			__func__, gain->R, gain->G, gain->B);
	}
}

bool htc_is_burst_bl_on(struct msm_fb_data_type *mfd, int value)
{
	struct mdss_panel_data *pdata;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct mdss_panel_info *panel_info = mfd->panel_info;
	struct htc_backlight1_table *brt_bl_table = &panel_info->brt_bl_table;
	int size = brt_bl_table->size;

	pdata = dev_get_platdata(&mfd->pdev->dev);

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata,
					panel_data);

	
	if (mfd->panel_info->burst_bl_value == 0)
		return false;

	if (!size || size < 2 || !brt_bl_table->brt_data)
		return false;

	if (ctrl_pdata->burst_on_level == 0 || ctrl_pdata->burst_off_level == 0)
		return false;

	if (htc_attr_stat[BURST_INDEX].req_value < 0)
		return false;

	htc_attr_stat[BURST_INDEX].cur_value = htc_attr_stat[BURST_INDEX].req_value;

	pr_debug("%s burst level=%d, value=%d, max brt=%d\n", __func__,
		htc_attr_stat[BURST_INDEX].cur_value, value, brt_bl_table->brt_data[size - 1]);

	if (htc_attr_stat[BURST_INDEX].cur_value >= ctrl_pdata->burst_on_level) {
		if(value >= brt_bl_table->brt_data[size - 1])
			return true;
	}

	return false;
}

