/*
 * FPC1020 Fingerprint sensor device driver
 *
 * This driver will control the platform resources that the FPC fingerprint
 * sensor needs to operate. The major things are probing the sensor to check
 * that it is actually connected and let the Kernel know this and with that also
 * enabling and disabling of regulators, enabling and disabling of platform
 * clocks, controlling GPIOs such as SPI chip select, sensor reset line, sensor
 * IRQ line, MISO and MOSI lines.
 *
 * The driver will expose most of its available functionality in sysfs which
 * enables dynamic control of these features from eg. a user space process.
 *
 * The sensor's IRQ events will be pushed to Kernel's event handling system and
 * are exposed in the drivers event node. This makes it possible for a user
 * space process to poll the input node and receive IRQ events easily. Usually
 * this node is available under /dev/input/eventX where 'X' is a number given by
 * the event system. A user space process will need to traverse all the event
 * nodes and ask for its parent's name (through EVIOCGNAME) which should match
 * the value in device tree named input-device-name.
 *
 * This driver will NOT send any SPI commands to the sensor it only controls the
 * electrical parts.
 *
 *
 * Copyright (c) 2015 Fingerprint Cards AB <tech@fingerprints.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License Version 2
 * as published by the Free Software Foundation.
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/wakelock.h>
#include <linux/cdev.h>

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/types.h>
#include <linux/slab.h>
#include <linux/atomic.h>
#include <linux/input.h>
#include <linux/rtc.h>

#ifdef CONFIG_FPC_SW23_HTC_DISABLE_CHARGING
#include <linux/power/htc_battery_common.h>
#endif 

#define FPC1020_RESET_LOW_US 1000
#define FPC1020_RESET_HIGH1_US 100
#define FPC1020_RESET_HIGH2_US 1250
#define PWR_ON_STEP_SLEEP 100
#define PWR_ON_STEP_RANGE1 100
#define PWR_ON_STEP_RANGE2 900
#define FPC_TTW_HOLD_TIME 1000

#define CONFIG_PM 1

static const char * const pctl_io_names[] = {
    "fp_io_reset_low",
    "fp_io_reset_high",
    "fp_io_irq_active",
#ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
    "fp_io_power_low",
    "fp_io_power_high"
#endif 
};

static const char * const pctl_tlmm_names[] = {
    "fp_reset_low",
    "fp_reset_high",
    "fp_irq_active",
#ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
    "fp_power_low",
    "fp_power_high"
#endif 
};

static const char *pctl_names[ARRAY_SIZE(pctl_tlmm_names)];
static int io_extender_flag = 0;

struct fpc1020_data {
    struct device *dev;
    struct pinctrl *fingerprint_pinctrl;
    struct pinctrl_state *pinctrl_state[ARRAY_SIZE(pctl_tlmm_names)];

    struct wake_lock ttw_wl;
    int irq_gpio;
    int rst_gpio;
#ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
    int pwr_gpio;
#endif 
    struct mutex lock;
    bool prepared;
    bool wakeup_enabled;
#ifdef CONFIG_FPC_SW23_HTC_RECORD_IRQ_COUNT
    int irq_count;
#endif 

#ifdef CONFIG_FPC_SW23_HTC_ADD_INPUT_DEVICE
    int event_type;
    int event_code;
    struct input_dev *idev;
#endif 
};

int32_t htc_register_input_device(struct device* dev, struct input_dev* idev, struct fpc1020_data *fpc_data)
{
    int ret = 0;
    
    
    idev = devm_input_allocate_device(dev);
    if (!idev) {
        dev_err(dev, "%s failed to allocate input device\n", __func__);
        ret =  -ENOMEM;
        goto out;
    }

    
    fpc_data->idev = idev;
    idev->name = "fpc1020";
    fpc_data->event_type = EV_MSC;
    fpc_data->event_code = MSC_SCAN;
    input_set_capability(fpc_data->idev, EV_MSC, MSC_SCAN);
    set_bit(EV_KEY, idev->evbit);
    set_bit(KEY_WAKEUP, idev->keybit);

    
    ret = input_register_device(idev);
    if (ret) {
        dev_err(dev, "%s failed to register input device\n", __func__); 
        goto out;
    }
out:
    return ret;
}
static ssize_t hal_footprint_set(struct device *dev,
   struct device_attribute *attr, const char *buf, size_t count)
{
    struct timespec ts;
    struct rtc_time tm;

    
    getnstimeofday(&ts);
    rtc_time_to_tm(ts.tv_sec, &tm);

    pr_info("fpc footprint:%s at (%02d-%02d %02d:%02d:%02d.%03lu)\n", buf,
        tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec/1000000);

    return count;
}
static DEVICE_ATTR(hal_footprint, S_IRUGO, NULL, hal_footprint_set);
static int read_irq_gpio(struct fpc1020_data *fpc1020)
{
    int irq_gpio;

    irq_gpio = gpio_get_value(fpc1020->irq_gpio);

    return irq_gpio;
}

static ssize_t irq_gpio_show(struct device *dev,
               struct device_attribute *attr, char *buf)
{
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int irq_gpio = read_irq_gpio(fpc1020);
    pr_info("fpc %s:%d\n", __func__, irq_gpio);

    return scnprintf(buf, PAGE_SIZE, "%i\n", irq_gpio);
}
static DEVICE_ATTR(irq_gpio, S_IRUGO, irq_gpio_show, NULL);

static int select_pin_ctl(struct fpc1020_data *fpc1020, const char *name)
{
    size_t i;
    int rc;
    struct device *dev = fpc1020->dev;

    if (io_extender_flag == 1)
        printk("%s : XA board, Using IO extender GPIO\n",__func__);
    else
        printk("%s : Not XA board, Using tlmm GPIO\n",__func__);

    for (i = 0; i < ARRAY_SIZE(fpc1020->pinctrl_state); i++) {
        const char *n = pctl_names[i];
        if (!strncmp(n, name, strlen(n))) {
            rc = pinctrl_select_state(fpc1020->fingerprint_pinctrl,
                    fpc1020->pinctrl_state[i]);
            if (rc)
                dev_err(dev, "cannot select '%s'\n", name);
            else
                printk("%s : Selected '%s'\n",__func__,name);
            goto exit;
        }
    }
    rc = -EINVAL;
    dev_err(dev, "%s:'%s' not found\n", __func__, name);
exit:
    return rc;
}

static ssize_t pinctl_set(struct device *dev,
    struct device_attribute *attr, const char *buf, size_t count)
{
    struct  fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int rc;
    mutex_lock(&fpc1020->lock);
    rc = select_pin_ctl(fpc1020, buf);
    mutex_unlock(&fpc1020->lock);
    return rc ? rc : count;
}
static DEVICE_ATTR(pinctl_set, S_IWUSR, NULL, pinctl_set);

static int hw_reset(struct  fpc1020_data *fpc1020)
{
    int irq_gpio, rc;
    struct device *dev = fpc1020->dev;

    rc = select_pin_ctl(fpc1020, "fp_reset_high");
    if (rc)
        goto exit;
    usleep_range(FPC1020_RESET_HIGH1_US, FPC1020_RESET_HIGH1_US + 100);

    rc = select_pin_ctl(fpc1020, "fp_reset_low");
    if (rc)
        goto exit;
    usleep_range(FPC1020_RESET_LOW_US, FPC1020_RESET_LOW_US + 100);

    rc = select_pin_ctl(fpc1020, "fp_reset_high");
    if (rc)
        goto exit;
    usleep_range(FPC1020_RESET_HIGH1_US, FPC1020_RESET_HIGH1_US + 100);

    irq_gpio = gpio_get_value(fpc1020->irq_gpio);
    dev_info(dev, "IRQ after reset %d\n", irq_gpio);
exit:
    return rc;
}

static ssize_t hw_reset_set(struct device *dev,
    struct device_attribute *attr, const char *buf, size_t count)
{
    int rc;
    struct  fpc1020_data *fpc1020 = dev_get_drvdata(dev);

    if (!strncmp(buf, "reset", strlen("reset"))){
        mutex_lock(&fpc1020->lock);
        rc = hw_reset(fpc1020);
        mutex_unlock(&fpc1020->lock);
    }
    else{
        return -EINVAL;
    }
    return rc ? rc : count;
}
static DEVICE_ATTR(hw_reset, S_IWUSR, NULL, hw_reset_set);

static int device_prepare(struct  fpc1020_data *fpc1020, bool enable)
{
    int rc = 0;
    int irq = 0;

    mutex_lock(&fpc1020->lock);
    irq = gpio_get_value(fpc1020->irq_gpio);
    printk("%s : irq = %d before hw_reset\n",__func__,irq);

    if (enable && !fpc1020->prepared)
    {
        fpc1020->prepared = true;
        if (io_extender_flag == 1) {
            (void)select_pin_ctl(fpc1020, "fp_io_reset_low");
            msleep(1);
            (void)select_pin_ctl(fpc1020, "fp_io_reset_high");
        } else {
            (void)select_pin_ctl(fpc1020, "fp_reset_low");
            msleep(1);
            (void)select_pin_ctl(fpc1020, "fp_reset_high");
        }
            usleep_range(PWR_ON_STEP_SLEEP, PWR_ON_STEP_RANGE1);
    }
    else {
        rc = 0;
    }

    irq = gpio_get_value(fpc1020->irq_gpio);
    printk("%s : irq = %d after hw_reset\n",__func__,irq);

    mutex_unlock(&fpc1020->lock);
    return rc;
}

static ssize_t wakeup_enable_set(struct device *dev,
    struct device_attribute *attr, const char *buf, size_t count)
{
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    size_t ret = count;

    mutex_lock(&fpc1020->lock);
    if (!strncmp(buf, "enable", strlen("enable"))) {
        fpc1020->wakeup_enabled = true;
        smp_wmb();
    } else if (!strncmp(buf, "disable", strlen("disable"))) {
        fpc1020->wakeup_enabled = false;
        smp_wmb();
    } else
        ret = -EINVAL;
    mutex_unlock(&fpc1020->lock);

    return ret;
}
static DEVICE_ATTR(wakeup_enable, S_IWUSR, NULL, wakeup_enable_set);


static ssize_t irq_get(struct device *device,
                 struct device_attribute *attribute,
                 char* buffer)
{
    struct fpc1020_data *fpc1020 = dev_get_drvdata(device);
    int irq = gpio_get_value(fpc1020->irq_gpio);
    return scnprintf(buffer, PAGE_SIZE, "%i\n", irq);
}


static ssize_t irq_ack(struct device *device,
                 struct device_attribute *attribute,
                 const char *buffer, size_t count)
{
    struct fpc1020_data *fpc1020 = dev_get_drvdata(device);
    dev_dbg(fpc1020->dev, "%s\n", __func__);
    return count;
}

static DEVICE_ATTR(irq, S_IRUSR | S_IWUSR, irq_get, irq_ack);


#ifdef CONFIG_FPC_SW23_HTC_RECORD_IRQ_COUNT
static ssize_t irq_count_get(struct device *device,
                 struct device_attribute *attribute,
                 char* buffer)
{
    struct fpc1020_data *fpc1020 = dev_get_drvdata(device);
    return scnprintf(buffer, PAGE_SIZE, "%i\n", fpc1020->irq_count);
}
static DEVICE_ATTR(irq_count, S_IRUSR, irq_count_get, NULL);
#endif 


#ifdef CONFIG_FPC_SW23_HTC_DISABLE_CHARGING
static ssize_t fp_disable_charging_set(struct device *device,
            struct device_attribute *attribute, const char *buf, size_t count)
{
    if (!strncmp(buf, "enable", strlen("enable"))) {
        pr_info("[fp] %s:%s\n", __func__, buf);
        htc_battery_charger_switch_internal(ENABLE_PWRSRC_FINGERPRINT);
    } else if (!strncmp(buf, "disable", strlen("disable"))) {
        pr_info("[fp] %s:%s\n", __func__, buf);
        htc_battery_charger_switch_internal(DISABLE_PWRSRC_FINGERPRINT);
    } else {
        pr_err("[fp] Wrong Parameter!!:%s\n", buf);
        return -EINVAL;
    }
    return count;
}
static DEVICE_ATTR(fp_disable_charge, S_IWUSR, NULL, fp_disable_charging_set);
#endif 

static struct attribute *attributes[] = {
    &dev_attr_pinctl_set.attr,
    &dev_attr_hw_reset.attr,
    &dev_attr_wakeup_enable.attr,
    &dev_attr_irq.attr,
#ifdef CONFIG_FPC_SW23_HTC_RECORD_IRQ_COUNT
    &dev_attr_irq_count.attr,
#endif 
    &dev_attr_hal_footprint.attr, 
    &dev_attr_irq_gpio.attr, 
#ifdef CONFIG_FPC_SW23_HTC_DISABLE_CHARGING
    &dev_attr_fp_disable_charge.attr,
#endif 
    NULL
};

static const struct attribute_group attribute_group = {
    .attrs = attributes,
};

static irqreturn_t fpc1020_irq_handler(int irq, void *handle)
{
    struct fpc1020_data *fpc1020 = handle;
    
    dev_dbg(fpc1020->dev, "%s\n", __func__);
    printk("%s : irq\n",__func__);

    smp_rmb();

    if (fpc1020->wakeup_enabled) {
        wake_lock_timeout(&fpc1020->ttw_wl,
                    msecs_to_jiffies(FPC_TTW_HOLD_TIME));
    }

    sysfs_notify(&fpc1020->dev->kobj, NULL, dev_attr_irq.attr.name);

#ifdef CONFIG_FPC_SW23_HTC_RECORD_IRQ_COUNT
    fpc1020->irq_count++;
#endif 

    return IRQ_HANDLED;
}

static int fpc1020_request_named_gpio(struct fpc1020_data *fpc1020,
        const char *label, int *gpio)
{
    struct device *dev = fpc1020->dev;
    struct device_node *np = dev->of_node;
    int rc = of_get_named_gpio(np, label, 0);
    if (rc < 0) {
        dev_err(dev, "failed to get '%s'\n", label);
        return rc;
    }
    *gpio = rc;
    rc = devm_gpio_request(dev, *gpio, label);
    if (rc) {
        dev_err(dev, "failed to request gpio %d\n", *gpio);
        return rc;
    }
    dev_dbg(dev, "%s %d\n", label, *gpio);
    printk("%s : %s %d\n",__func__, label, *gpio);
    return 0;
}

static int fpc1020_probe(struct platform_device *spi)
{
#ifdef CONFIG_FPC_SW23_HTC_ADD_INPUT_DEVICE
    struct input_dev *input_dev;
#endif 
    struct device *dev = &spi->dev;
    int rc = 0;
    size_t i;
    int irqf;
    struct device_node *np = dev->of_node;
    struct fpc1020_data *fpc1020 = devm_kzalloc(dev, sizeof(*fpc1020),
            GFP_KERNEL);

    printk("[fingerprint] %s\n", __func__);

    if (!fpc1020) {
        dev_err(dev,"failed to allocate memory for struct fpc1020_data\n");
        rc = -ENOMEM;
        goto exit;
    }

    fpc1020->dev = dev;
    dev_set_drvdata(dev, fpc1020);

    if (!np) {
        dev_err(dev, "no of node found\n");
        rc = -EINVAL;
        goto exit;
    }

    if (of_property_read_bool(dev->of_node, "htc,use_io_extender")) {
        dev_info(dev, "XA board, Using IO extender GPIO\n");
        io_extender_flag = 1;
        for (i = 0; i < ARRAY_SIZE(pctl_names) ; i++)
            
            pctl_names[i] = pctl_io_names[i];
    } else {
        dev_info(dev, "Not XA board, Using tlmm GPIO\n");
        for (i = 0; i < ARRAY_SIZE(pctl_names) ; i++ )
           
            pctl_names[i] = pctl_tlmm_names[i];
    }

#ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
    rc = fpc1020_request_named_gpio(fpc1020, "fp_gpio_pwr",
            &fpc1020->rst_gpio);
    if (rc)
        goto exit;
#endif 

    rc = fpc1020_request_named_gpio(fpc1020, "fp_gpio_irq",
            &fpc1020->irq_gpio);
    if (rc)
        goto exit;

    rc = fpc1020_request_named_gpio(fpc1020, "fp_gpio_rst",
            &fpc1020->rst_gpio);
    if (rc)
        goto exit;

    fpc1020->prepared = false;
    fpc1020->fingerprint_pinctrl = devm_pinctrl_get(dev);
    if (IS_ERR(fpc1020->fingerprint_pinctrl)) {
        if (PTR_ERR(fpc1020->fingerprint_pinctrl) == -EPROBE_DEFER) {
            dev_info(dev, "pinctrl not ready\n");
            rc = -EPROBE_DEFER;
            goto exit;
        }
        dev_err(dev, "Target does not use pinctrl\n");
        fpc1020->fingerprint_pinctrl = NULL;
        rc = -EINVAL;
        goto exit;
    }

    for (i = 0; i < ARRAY_SIZE(fpc1020->pinctrl_state); i++) {
        const char *n = pctl_names[i];
        struct pinctrl_state *state =

        pinctrl_lookup_state(fpc1020->fingerprint_pinctrl, n);
        if (IS_ERR(state)) {
            dev_err(dev, "cannot find '%s'\n", n);
            rc = -EINVAL;
            goto exit;
        }
        fpc1020->pinctrl_state[i] = state;
        printk("%s: found pin control %s, i=%d\n",__func__, n, (int) i);
    }

    if(io_extender_flag == 1) {
 #ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
        rc = select_pin_ctl(fpc1020, "fp_io_power_high");
        if (rc)
            goto exit;
#endif 

        rc = select_pin_ctl(fpc1020, "fp_io_reset_low");
        if (rc)
            goto exit;

        rc = select_pin_ctl(fpc1020, "fp_io_irq_active");
        if (rc)
            goto exit;
    } else {
#ifdef CONFIG_FPC_SW23_HTC_ENABLE_POWER
        rc = select_pin_ctl(fpc1020, "fp_power_high");
        if (rc)
            goto exit;
#endif 

        rc = select_pin_ctl(fpc1020, "fp_reset_low");
        if (rc)
            goto exit;

        rc = select_pin_ctl(fpc1020, "fp_irq_active");
        if (rc)
            goto exit;
    }
#ifdef CONFIG_FPC_SW23_HTC_ADD_INPUT_DEVICE
    rc = htc_register_input_device(dev, input_dev, fpc1020);
    if (rc)
        goto exit;
#endif 

    fpc1020->wakeup_enabled = false;
    irqf = IRQF_TRIGGER_RISING | IRQF_ONESHOT;
    if (of_property_read_bool(dev->of_node, "fpc,enable-wakeup")) {
        irqf |= IRQF_NO_SUSPEND;
        device_init_wakeup(dev, 1);
    }
    mutex_init(&fpc1020->lock);
    rc = devm_request_threaded_irq(dev, gpio_to_irq(fpc1020->irq_gpio),
            NULL, fpc1020_irq_handler, irqf,
            dev_name(dev), fpc1020);
    if (rc) {
        dev_err(dev, "could not request irq %d\n",
                gpio_to_irq(fpc1020->irq_gpio));
        goto exit;
    }
    dev_dbg(dev, "requested irq %d\n", gpio_to_irq(fpc1020->irq_gpio));

    
    enable_irq_wake(gpio_to_irq(fpc1020->irq_gpio));

    wake_lock_init(&fpc1020->ttw_wl, WAKE_LOCK_SUSPEND, "fpc_ttw_wl");

    rc = sysfs_create_group(&dev->kobj, &attribute_group);
    if (rc) {
        dev_err(dev, "could not create sysfs\n");
        goto exit;
    }

    if (of_property_read_bool(dev->of_node, "fpc,enable-on-boot")) {
        dev_info(dev, "Enabling hardware\n");
        (void)device_prepare(fpc1020, true);
    }

#ifdef CONFIG_FPC_SW23_HTC_RECORD_IRQ_COUNT
    fpc1020->irq_count = 0;
#endif 

    dev_info(dev, "%s: ok\n", __func__);
exit:
    return rc;
}

static int fpc1020_remove(struct platform_device *spi)
{
    struct  fpc1020_data *fpc1020 = dev_get_drvdata(&spi->dev);

    sysfs_remove_group(&spi->dev.kobj, &attribute_group);
    mutex_destroy(&fpc1020->lock);
    wake_lock_destroy(&fpc1020->ttw_wl);
    dev_info(&spi->dev, "%s\n", __func__);
    return 0;
}

static struct of_device_id fpc1020_of_match[] = {
    { .compatible = "fpc,fpc1272", },
    {}
};
MODULE_DEVICE_TABLE(of, fpc1020_of_match);

#ifdef CONFIG_PM
static int fpc1020_suspend(struct device *dev)
{
    int ret = 0;
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int irq_gpio_level;

    pr_info("%s+\n", __func__);

    irq_gpio_level = read_irq_gpio(fpc1020);
    if (irq_gpio_level != 0)
        dev_info(dev, "%s irq_gpio_level:%d\n", __func__, irq_gpio_level);

    pr_info("%s- ret:%d\n", __func__, ret);

    return 0;
}

static int fpc1020_resume(struct device *dev)
{
    int ret = 0;
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int irq_gpio_level;

    pr_info("%s+\n", __func__);

    irq_gpio_level = read_irq_gpio(fpc1020);
    if (irq_gpio_level != 0)
        dev_info(dev, "%s irq_gpio_level:%d\n", __func__, irq_gpio_level);

    pr_info("%s- ret:%d\n", __func__, ret);

    return ret;
}

static int fpc1020_suspend_noirq(struct device *dev)
{
    int ret = 0;
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int irq_gpio_level;

    pr_info("%s+\n", __func__);

    irq_gpio_level = read_irq_gpio(fpc1020);
    if (irq_gpio_level != 0)
        dev_info(dev, "%s irq_gpio_level:%d\n", __func__, irq_gpio_level);

    pr_info("%s- ret:%d\n", __func__, ret);

    return ret;
}

static int fpc1020_resume_noirq(struct device *dev)
{
    int ret = 0;
    struct fpc1020_data *fpc1020 = dev_get_drvdata(dev);
    int irq_gpio_level;

    pr_info("%s+\n", __func__);

    irq_gpio_level = read_irq_gpio(fpc1020);
    if (irq_gpio_level != 0)
        dev_info(dev, "%s irq_gpio_level:%d\n", __func__, irq_gpio_level);

    pr_info("%s- ret:%d\n", __func__, ret);

    return ret;
}

static const struct dev_pm_ops fpc1020_power_dev_pm_ops = {
    .suspend_noirq = fpc1020_suspend_noirq,
    .resume_noirq = fpc1020_resume_noirq,
    .suspend = fpc1020_suspend,
    .resume = fpc1020_resume,
};
#endif 


static struct platform_driver fpc1020_driver = {
    .driver = {
        .name   = "fpc1020",
        .owner  = THIS_MODULE,
        .of_match_table = fpc1020_of_match,
#ifdef CONFIG_PM
          .pm = &fpc1020_power_dev_pm_ops,
#endif
    },
    .probe  = fpc1020_probe,
    .remove = fpc1020_remove,
};

static int __init fpc1020_init(void)
{
    printk("%s\n", __func__);
    platform_driver_register(&fpc1020_driver);
    return 0;
}

static void __exit fpc1020_exit(void)
{
    printk("%s\n", __func__);
    platform_driver_unregister(&fpc1020_driver);
}

module_init(fpc1020_init);
module_exit(fpc1020_exit);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Aleksej Makarov");
MODULE_AUTHOR("Henrik Tillman <henrik.tillman@fingerprints.com>");
MODULE_DESCRIPTION("FPC1020 Fingerprint sensor device driver.");

