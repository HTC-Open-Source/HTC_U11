/*
 * Copyright (C) 2016 Richtek Technology Corp.
 *
 * drivers/misc/mediatek/pd/tcpc_usb_cb.c
 * TCPC USB Call Back Driver
 *
 * Author: Sakya <jeff_chang@richtek.com>
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of_device.h>
#include <linux/slab.h>
#include <linux/power_supply.h>
#include <linux/regulator/consumer.h>
#include <linux/usb/class-dual-role.h>
#include <linux/usb/pd_core.h>
#include <linux/usb/tcpci_core.h>
#include <linux/usb/tcpm.h>
#include <typec.h>

#define TCPC_USB_INFO(format, args...)	\
	pr_info("TCPC-USB " format, ##args)

#define TCPC_USB_DBG(format, args...)	\
	pr_debug("TCPC-USB " format, ##args)

static struct tcpc_device *tcpc_dev;
static struct notifier_block usb_nb;
static struct usbtypc *exttypec;
static bool otg_attached;

extern void msm_otg_set_id_state(int id);
static int tcpc_usb_cb_typec_audio_accessory_alert(int on);
static int tcpc_usb_cb_enable_vbus(int on);
static int tcpc_usb_cb_enable_ext_vbus(int on);
static int tcpc_usb_cb_enable_vconn(int on);
static int tcpc_usb_cb_set_sink_current(uint8_t rp_level);
bool is_during_swap(void);
bool is_pd_explicit_contract(void);


static int usb_tcp_notifier_call(struct notifier_block *nb,
				unsigned long event, void *data)
{
	struct tcp_notify *noti = data;
	static uint8_t rp_level_old = 0;

	TCPC_USB_DBG("%s event: %02lu\n", __func__, event);
	switch (event) {
	case TCP_NOTIFY_TYPEC_STATE:
		TCPC_USB_INFO("%s polarity = %d, rp_level = %d, state %d -> %d\n",
			__func__, noti->typec_state.polarity, noti->typec_state.rp_level,
			noti->typec_state.old_state, noti->typec_state.new_state);
		switch (noti->typec_state.new_state) {
		case TYPEC_UNATTACHED: 
			if (noti->typec_state.old_state == TYPEC_ATTACHED_SNK) {
				TCPC_USB_INFO("%s typec unattached snk, notify battery driver Rp level %d\n",
					      __func__, TYPEC_CC_VOLT_OPEN);
				tcpc_usb_cb_set_sink_current(TYPEC_CC_VOLT_OPEN);
				rp_level_old = TYPEC_CC_VOLT_OPEN;
			} else if (noti->typec_state.old_state == TYPEC_ATTACHED_SRC) {
				TCPC_USB_INFO("%s typec unattached src, otg_attached=%d\n", __func__, otg_attached);
				if (otg_attached) { 
					msm_otg_set_id_state(1);
					otg_attached = false;
				}
			} else if (noti->typec_state.old_state == TYPEC_ATTACHED_AUDIO) {
				TCPC_USB_INFO("%s typec audio unattached\n", __func__);
				tcpc_usb_cb_typec_audio_accessory_alert(0);
			}
			break;
		case TYPEC_ATTACHED_SNK: 
			TCPC_USB_INFO("%s typec attached sink\n", __func__);
			if (noti->typec_state.rp_level != rp_level_old) {
				TCPC_USB_INFO("%s notify battery driver Rp level change from %d to %d\n",
					      __func__, rp_level_old, noti->typec_state.rp_level);
				tcpc_usb_cb_set_sink_current(noti->typec_state.rp_level);
				rp_level_old = noti->typec_state.rp_level;
			}
			break;
		case TYPEC_ATTACHED_SRC:
			
			if (is_during_swap()) {
				TCPC_USB_INFO("%s typec attached source during swap\n", __func__);
				break;
			}
			msm_otg_set_id_state(0);
			otg_attached = true;
			TCPC_USB_INFO("%s typec attached source\n", __func__);
			break;
		case TYPEC_ATTACHED_AUDIO:
			TCPC_USB_INFO("%s typec attached audio\n", __func__);
			tcpc_usb_cb_typec_audio_accessory_alert(1);
			break;
		default:
			break;
		}
		break;
	case TCP_NOTIFY_SOURCE_VCONN:
		TCPC_USB_INFO("%s set vconn %d\n", __func__, noti->en_state.en);
		tcpc_usb_cb_enable_vconn(noti->en_state.en);
		break;
	case TCP_NOTIFY_SOURCE_VBUS:
		if (noti->vbus_state.mv) {
			TCPC_USB_INFO("%s: source vbus\n", __func__);
			tcpc_usb_cb_enable_vbus(1);
		} else {
			TCPC_USB_INFO("%s: disable vbus\n", __func__);
			tcpc_usb_cb_enable_vbus(0);
		}
		break;
	case TCP_NOTIFY_SINK_VBUS:
		if (noti->vbus_state.mv) {
			TCPC_USB_INFO("%s sink_vbus %dmv, %dma, trigger reason %d\n", __func__,
				noti->vbus_state.mv, noti->vbus_state.ma, noti->vbus_state.type);
		}
		break;
	case TCP_NOTIFY_DR_SWAP:
		if (noti->swap_state.new_role == PD_ROLE_UFP)
			msm_otg_set_id_state(1);
		else if (noti->swap_state.new_role == PD_ROLE_DFP)
			msm_otg_set_id_state(0);
		break;
	case TCP_NOTIFY_PD_STATE:
		if (noti->pd_state.connected == PD_CONNECT_PE_READY_SNK ||
			noti->pd_state.connected == PD_CONNECT_PE_READY_SRC ||
			noti->pd_state.connected == PD_CONNECT_NONE) {
#ifdef CONFIG_DUAL_ROLE_USB_INTF
			dual_role_instance_changed(tcpc_dev->dr_usb);
#endif 
		}
		break;
	}
	return NOTIFY_OK;
}

int register_typec_switch_callback(struct device *i2c_dev, struct pinctrl *pinctrl)
{
	int ret;

	TCPC_USB_INFO("Register tcpc_usb_cb driver\n");

	exttypec->i2c_dev = i2c_dev;
	exttypec->pinctrl = pinctrl;
	tcpc_dev = tcpc_dev_get_by_name("type_c_port0");
	if (!tcpc_dev) {
		pr_err("%s get tcpc device type_c_port0 fail\n",
							__func__);
		return -ENODEV;
	}

	usb_nb.notifier_call = usb_tcp_notifier_call;
	ret = register_tcp_dev_notifier(tcpc_dev, &usb_nb);
	if (ret < 0) {
		pr_err("%s: register usb tcpc notifer fail\n",
							__func__);
		return -EINVAL;
	}

	return 0;
}
EXPORT_SYMBOL_GPL(register_typec_switch_callback);

bool is_during_swap(void)
{
	pr_info("%s: during_swap = %d\n", __func__, tcpc_dev->pd_port.during_swap);
	return tcpc_dev->pd_port.during_swap;
}
EXPORT_SYMBOL_GPL(is_during_swap);

bool is_pd_explicit_contract(void)
{
	pr_info("%s: explicit_contract = %d\n", __func__, tcpc_dev->pd_port.explicit_contract);
	return tcpc_dev->pd_port.explicit_contract;
}
EXPORT_SYMBOL_GPL(is_pd_explicit_contract);

int htc_typec_enable(bool enable)
{
	TCPC_USB_INFO("%s: enable= %d\n", __func__, enable);
	return tcpm_typec_disable_function(tcpc_dev, !enable);
}
EXPORT_SYMBOL_GPL(htc_typec_enable);

int unregister_typec_switch_callback(void)
{
	TCPC_USB_INFO("UnRegister tcpc_usb_cb driver\n");

	return 0;
}

static int tcpc_usb_cb_typec_audio_accessory_alert(int on)
{
	struct pinctrl_state *set_state;
	int ret = 0;

	set_state = pinctrl_lookup_state(exttypec->pinctrl,
							on ? "audio_accessory_on" : "audio_accessory_off");
	if (IS_ERR(set_state)) {
		pr_err("%s: Cannot get pinctrl state\n", __func__);
		return PTR_ERR(set_state);
	}

	ret = pinctrl_select_state(exttypec->pinctrl, set_state);

	return ret;
}

static int tcpc_usb_cb_enable_vbus(int on)
{
	int ret = 0, retry = 0;

	do {
		if (!exttypec->vbus_otg) {
			pr_err("%s: vbus_otg is NULL\n", __func__);
			exttypec->vbus_otg = devm_regulator_get(exttypec->i2c_dev, "vbus_otg");
			if (IS_ERR(exttypec->vbus_otg)) {
				pr_err("Unable to get vbus_otg\n");
				ret = PTR_ERR(exttypec->vbus_otg);
				exttypec->vbus_otg = NULL;
				if (retry > 10 || !on)
					return ret;
			} else
				ret = 0;
		}

		if (ret < 0) {
			msleep(1000);
			retry++;
		}
	} while (ret < 0);

	pr_info("%s: on=%d\n", __func__, on);

	if (on) {
		if (!regulator_is_enabled(exttypec->vbus_otg)) {
			ret = regulator_enable(exttypec->vbus_otg);
			if (ret) {
				pr_err("%s: unable to enable vbus_otg\n", __func__);
				return ret;
			}
		}
		tcpc_usb_cb_enable_ext_vbus(on);
	} else {
		tcpc_usb_cb_enable_ext_vbus(on);
		if (regulator_is_enabled(exttypec->vbus_otg)) {
			ret = regulator_disable(exttypec->vbus_otg);
			if (ret) {
				pr_err("%s: unable to disable vbus_otg\n", __func__);
				return ret;
			}
		}
	}

	return ret;
}

static int tcpc_usb_cb_enable_ext_vbus(int on)
{
	int ret = 0, retry = 0;

	do {
		if (!exttypec->ext_vbus_otg) {
			pr_err("%s: ext_vbus_otg is NULL\n", __func__);
			exttypec->ext_vbus_otg = devm_regulator_get(exttypec->i2c_dev, "external-vbus");
			if (IS_ERR(exttypec->ext_vbus_otg)) {
				pr_err("Unable to get ext_vbus_otg\n");
				ret = PTR_ERR(exttypec->ext_vbus_otg);
				exttypec->ext_vbus_otg = NULL;
				if (retry > 10 || !on)
					return ret;
			} else
				ret = 0;
		}

		if (ret < 0) {
			msleep(1000);
			retry++;
		}
	} while (ret < 0);

	pr_info("%s: on=%d\n", __func__, on);

	if (on) {
		if (!regulator_is_enabled(exttypec->ext_vbus_otg)) {
			ret = regulator_enable(exttypec->ext_vbus_otg);
			if (ret) {
				pr_err("%s: unable to enable ext_vbus_otg, errno=%d\n", __func__, ret);
				return ret;
			}
		}
	} else {
		if (regulator_is_enabled(exttypec->ext_vbus_otg)) {
			ret = regulator_disable(exttypec->ext_vbus_otg);
			if (ret) {
				pr_err("%s: unable to disable ext_vbus_otg, errno=%d\n", __func__, ret);
				return ret;
			}
		}
	}

	return ret;

}

static int tcpc_usb_cb_enable_vconn(int on)
{
	struct pinctrl_state *set_state;
	int ret = 0;

	set_state = pinctrl_lookup_state(exttypec->pinctrl,
					 on ? "smartbst_5v_on" : "smartbst_5v_off");
	if (IS_ERR(set_state)) {
		pr_err("%s: Cannot get pinctrl state\n", __func__);
		return PTR_ERR(set_state);
	}

	ret = pinctrl_select_state(exttypec->pinctrl, set_state);

	return ret;
}

static int tcpc_usb_cb_set_sink_current(uint8_t rp_level)
{
	union power_supply_propval val = {0,};
	int ret = -ENODEV;

	switch (rp_level) {
	case TYPEC_CC_VOLT_SNK_DFT:
		val.intval = 1;
		break;
	case TYPEC_CC_VOLT_SNK_1_5:
		val.intval = 2;
		break;
	case TYPEC_CC_VOLT_SNK_3_0:
		val.intval = 3;
		break;
	default:
		val.intval = 0;
	}

	if (!exttypec->batt_psy)
		exttypec->batt_psy = power_supply_get_by_name("battery");

	if (exttypec->batt_psy && exttypec->batt_psy->set_property)
		ret = exttypec->batt_psy->set_property(exttypec->batt_psy,
						       POWER_SUPPLY_PROP_TYPEC_SINK_CURRENT,
						       &val);
	return ret;
}

static int tcpc_usb_cb_probe(struct platform_device *pdev)
{
	pr_info("%s\n", __func__);

	exttypec = kzalloc(sizeof(struct usbtypc), GFP_KERNEL);

	pr_info("%s OK!!\n", __func__);
	return 0;
}

static int tcpc_usb_cb_remove(struct platform_device *pdev)
{
	unregister_tcp_dev_notifier(tcpc_dev, &usb_nb);
	return 0;
}

static const struct of_device_id tcpc_usb_cb_of_match[] = {
	{ .compatible = "tcpc_usb_cb" },
	{ }
};
MODULE_DEVICE_TABLE(of, tcpc_usb_cb_of_match);

static struct platform_driver tcpc_usb_cb_driver = {
	.driver = {
		.name = "tcpc-usb-cb",
		.of_match_table = of_match_ptr(tcpc_usb_cb_of_match),
	},
	.probe = tcpc_usb_cb_probe,
	.remove = tcpc_usb_cb_remove,
};

static int __init tcpc_usb_cb_init(void)
{
	return platform_driver_register(&tcpc_usb_cb_driver);
}

static void __exit tcpc_usb_cb_exit(void)
{
	platform_driver_unregister(&tcpc_usb_cb_driver);
}

subsys_initcall(tcpc_usb_cb_init);
module_exit(tcpc_usb_cb_exit);

MODULE_AUTHOR("Jeff Chang");
MODULE_DESCRIPTION("Richtek TCPC USB Call Back Driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0.0_MTK");
