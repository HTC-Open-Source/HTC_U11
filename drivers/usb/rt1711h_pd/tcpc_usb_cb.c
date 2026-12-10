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

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of_device.h>
#include <linux/slab.h>
#include <linux/usb/class-dual-role.h>
#include <linux/usb/tcpm.h>
#include <linux/of_gpio.h>


#define TCPC_USB_INFO(format, args...)	\
	pr_info("TCPC-USB " format, ##args)
#define TCPC_USB_ERROR(format, args...) \
    pr_err("TCPC-USB" format, ##args)

static struct tcpc_device *tcpc_dev;
static struct notifier_block usb_nb;
static bool otg_attached;

static char *TCP_NOTIFY_STRING[TCP_NOTIFY_NUM] = {
	"TCP_NOTIFY_DIS_VBUS_CTRL",
	"TCP_NOTIFY_SOURCE_VCONN",
	"TCP_NOTIFY_SOURCE_VBUS",
	"TCP_NOTIFY_SINK_VBUS",
	"TCP_NOTIFY_PR_SWAP",
	"TCP_NOTIFY_DR_SWAP",
	"TCP_NOTIFY_VCONN_SWAP",
	"TCP_NOTIFY_ENTER_MODE",
	"TCP_NOTIFY_EXIT_MODE",
	"TCP_NOTIFY_AMA_DP_STATE",
	"TCP_NOTIFY_AMA_DP_ATTENTION",
	"TCP_NOTIFY_AMA_DP_HPD_STATE",

	"TCP_NOTIFY_TYPEC_STATE",
	"TCP_NOTIFY_PD_STATE",

#ifdef CONFIG_USB_PD_UVDM
	"TCP_NOTIFY_UVDM",
#endif 

#ifdef CONFIG_USB_PD_ALT_MODE_RTDC
	"TCP_NOTIFY_DC_EN_UNLOCK",
#endif	

#ifdef CONFIG_TYPEC_NOTIFY_ATTACHWAIT_SNK
	"TCP_NOTIFY_ATTACHWAIT_SNK",
#endif	

#ifdef CONFIG_TYPEC_NOTIFY_ATTACHWAIT_SRC
	"TCP_NOTIFY_ATTACHWAIT_SRC",
#endif	

	"TCP_NOTIFY_EXT_DISCHARGE",
};

int audio_function_gpio = 0;
extern void msm_otg_set_id_state(int); 



static void init_audio_function(struct device* dev)
{
    struct device_node *node;
    uint8_t ret;

    
    
    node = dev->of_node;
    if (node != NULL) {
        audio_function_gpio = of_get_named_gpio(node, "une,audio_function-gpio", 0);
        TCPC_USB_INFO("%s : audio_function_gpio = %d\n",__func__,audio_function_gpio);   
    } else {
        TCPC_USB_ERROR("%s : Not found rt1711_cb node\n",__func__);
    }

    
    gpio_direction_output(audio_function_gpio, 1);
    ret = gpio_get_value(audio_function_gpio);
    TCPC_USB_INFO("%s : audio_gpio's voltage is in %s level\n",__func__, (ret == 1) ? "High" : "Low");

}
static void enable_audio_function(uint8_t on)
{
    uint8_t open = on;
    uint8_t val;
    
    gpio_direction_output(audio_function_gpio, open);
    val = gpio_get_value(audio_function_gpio);
    if (open == val) {
        TCPC_USB_INFO("%s : %s audio correct!\n",__func__, ((on == 0) ? "Enable" : "Disable"));
    } else {
        TCPC_USB_ERROR("%s : %s audio fail!\n",__func__, ((on == 0) ? "Enable" : "Disable"));
    }
}

static int usb_tcp_notifier_call(struct notifier_block *nb,
				unsigned long event, void *data)
{
	struct tcp_notify *noti = data;

	TCPC_USB_INFO("%s event: %02lu (%s)\n", __func__, event, (event < TCP_NOTIFY_NUM) ? TCP_NOTIFY_STRING[event] : "NULL"); 
	switch (event) {
	case TCP_NOTIFY_TYPEC_STATE:
		TCPC_USB_INFO("%s polarity = %d, rp_level = %d\n", __func__,
			noti->typec_state.polarity, noti->typec_state.rp_level);
		switch (noti->typec_state.new_state) {
		case TYPEC_UNATTACHED: 
			if (noti->typec_state.old_state == TYPEC_ATTACHED_SNK)
                TCPC_USB_INFO("%s : Leave Peripheral mode\n",__func__);
			else if (noti->typec_state.old_state == TYPEC_ATTACHED_AUDIO && audio_function_gpio) {
                enable_audio_function(1);
			}
			break;
		case TYPEC_ATTACHED_SNK: 
            TCPC_USB_INFO("%s : Enter Peripheral mode\n",__func__);
			break;
		case TYPEC_ATTACHED_AUDIO: 
			if (audio_function_gpio) 
                enable_audio_function(0);
			break;
		default:
			break;
		}
		break;
	case TCP_NOTIFY_SOURCE_VBUS:
		if (noti->vbus_state.mv) { 
            msm_otg_set_id_state(0); 
            TCPC_USB_INFO("%s : Enter Host mode\n",__func__);
			otg_attached = true;
		} else {
			if (otg_attached) { 
                msm_otg_set_id_state(1);  
                TCPC_USB_INFO("%s : Leave Host mode\n",__func__);
				otg_attached = false;
			}
		}
		break;
	case TCP_NOTIFY_SINK_VBUS:
		if (noti->vbus_state.mv) {
			TCPC_USB_INFO("%s sink_vbus %dmv, %dma\n", __func__,
				noti->vbus_state.mv, noti->vbus_state.ma);
		}
		break;
	}
	return NOTIFY_OK;
}

int register_typec_switch_callback(void)
{
	int ret;

	TCPC_USB_INFO("%s : Register driver RT1711 callback driver!\n",__func__);

	tcpc_dev = tcpc_dev_get_by_name("type_c_port0");
	if (!tcpc_dev) {
		TCPC_USB_ERROR("%s get tcpc device type_c_port0 fail\n",__func__);
		return -ENODEV;
	}

	usb_nb.notifier_call = usb_tcp_notifier_call;
	ret = register_tcp_dev_notifier(tcpc_dev, &usb_nb);
	if (ret < 0) {
		TCPC_USB_ERROR("%s: register usb tcpc notifer fail\n",__func__);
		return -EINVAL;
	}
    return 0;
}
EXPORT_SYMBOL_GPL(register_typec_switch_callback);

int unregister_typec_switch_callback(void)
{
	TCPC_USB_INFO("%s : UnRegister RT1711 driver!!\n",__func__);
	return 0;
}

static int tcpc_usb_cb_probe(struct platform_device *pdev)
{
	int ret = 0;

	pr_info("%s\n", __func__);


    init_audio_function(&pdev->dev);
    ret = register_typec_switch_callback();
    if (ret != 0)
        return ret;

	pr_info("%s OK!!\n", __func__);
	return ret;
}

static int tcpc_usb_cb_remove(struct platform_device *pdev)
{
	unregister_tcp_dev_notifier(tcpc_dev, &usb_nb);
	return 0;
}

static const struct of_device_id tcpc_usb_cb_of_match[] = {
	{ .compatible = "rt1711_cb" }, 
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

fs_initcall(tcpc_usb_cb_init); 
module_exit(tcpc_usb_cb_exit);

MODULE_AUTHOR("Jeff Chang");
MODULE_DESCRIPTION("Richtek TCPC USB Call Back Driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0.0_MTK");
