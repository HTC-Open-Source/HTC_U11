/*
 * Driver for the TCA6418E GPIO Pin controller
 *
 * Copyright (C) 2016 HTC Corporation.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/atomic.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_fdt.h>
#include <linux/of_gpio.h>
#include <linux/of.h>
#include <linux/pinctrl/machine.h>
#include <linux/pinctrl/pinconf-generic.h>
#include <linux/pinctrl/pinconf.h>
#include <linux/pinctrl/pinctrl.h>
#include <linux/pinctrl/pinmux.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

#include "core.h"
#include "pinconf.h"

#define TCA6418_I2C_NAME "tca6418-i2c"

#define TCA6418E_REGBASE_DAT_STAT          (0x14)
#define TCA6418E_REGBASE_DAT_OUT           (0x17)
#define TCA6418E_REGBASE_OUTPUT_ENABLE     (0x23)
#define TCA6418E_REGBASE_PULLDOWN_DISABLE  (0x2C)

#define pin_offset(pin) \
	((uint8_t) ((uint8_t) pin / 8))

#define pin_bit(pin) \
	((uint8_t) (pin > 7 ? pin % 8 : 7 - (pin % 8)))

struct devref {
	atomic_t count; 
	struct device_node *pnode;
	struct i2c_client *client;
	struct devref *next;
};

static struct devref *devrefs = NULL;
static DEFINE_SPINLOCK(devrefs_lock);

static struct devref *devref_get(struct devref *dref)
{
	return atomic_add_unless(&dref->count, 1, -1) ?
		dref : NULL;
}

static void devref_put(struct devref *dref)
{
	atomic_dec(&dref->count);
}

static struct devref *find_devref_by_node(struct device_node *pnode)
{
	unsigned long flags;
	struct devref *dref;

	spin_lock_irqsave(&devrefs_lock, flags);
	dref = devrefs;
	spin_unlock_irqrestore(&devrefs_lock, flags);

	for (; dref != NULL; dref = dref->next)
		if (dref->pnode == pnode)
			return dref;

	return NULL;
}

static struct devref *register_devref(struct i2c_client *client,
		struct device_node *pnode)
{
	struct devref *dref;

	dref = find_devref_by_node(pnode);

	if (!dref) {
		unsigned long flags;

		dref = devm_kmalloc(&client->dev, sizeof(*dref), GFP_KERNEL);
		if (!dref)
			return ERR_PTR(-ENOMEM);

		dref->pnode = pnode;
		atomic_set(&dref->count, -1);

		spin_lock_irqsave(&devrefs_lock, flags);
		dref->next = devrefs;
		devrefs = dref;
		spin_unlock_irqrestore(&devrefs_lock, flags);
	}

	dref->client = client;
	atomic_set(&dref->count, 0);
	return dref;
}

static void unregister_devref(struct devref *dref)
{
	while (atomic_cmpxchg(&dref->count, 0, -1))
		schedule_timeout(msecs_to_jiffies(200));

}

static int tca6418_writeb(struct i2c_client *client, uint8_t addr, uint8_t *buf)
{
	int ret;
	uint8_t out_buf[2];
	struct i2c_msg msgs[] = {
		{
			.addr = client->addr,
			.flags = 0,
			.len = 2,
			.buf = out_buf,
		}
	};

	out_buf[0] = addr;
	out_buf[1] = *buf;

	ret = i2c_transfer(client->adapter, msgs, ARRAY_SIZE(msgs));
	if (ret < 0)
		return ret;
	if (ret != ARRAY_SIZE(msgs))
		return -EAGAIN;
	return 0;
}

static int tca6418_readb(struct i2c_client *client, uint8_t addr, uint8_t *buf)
{
	int ret;
	struct i2c_msg msgs[] = {
		{
			.addr = client->addr,
			.flags = 0,
			.len = sizeof(addr),
			.buf = &addr,
		},
		{
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = buf,
		}
	};

	ret = i2c_transfer(client->adapter, msgs, ARRAY_SIZE(msgs));
	if (ret < 0)
		return ret;
	if (ret != ARRAY_SIZE(msgs))
		return -EAGAIN;
	return 0;
}

struct tca6418_data {
	struct gpio_chip gpioc;
	struct pinctrl_dev *pctrl;
	struct devref *devref;
	struct mutex reglock;
};

static const struct pinctrl_pin_desc tca6418_pins[] = {
	PINCTRL_PIN(0,  "gpio0"),
	PINCTRL_PIN(1,  "gpio1"),
	PINCTRL_PIN(2,  "gpio2"),
	PINCTRL_PIN(3,  "gpio3"),
	PINCTRL_PIN(4,  "gpio4"),
	PINCTRL_PIN(5,  "gpio5"),
	PINCTRL_PIN(6,  "gpio6"),
	PINCTRL_PIN(7,  "gpio7"),
	PINCTRL_PIN(8,  "gpio8"),
	PINCTRL_PIN(9,  "gpio9"),
	PINCTRL_PIN(10, "gpio10"),
	PINCTRL_PIN(11, "gpio11"),
	PINCTRL_PIN(12, "gpio12"),
	PINCTRL_PIN(13, "gpio13"),
	PINCTRL_PIN(14, "gpio14"),
	PINCTRL_PIN(15, "gpio15"),
	PINCTRL_PIN(16, "gpio16"),
	PINCTRL_PIN(17, "gpio17"),
};

static int tca6418_get_groups_count(struct pinctrl_dev *pctldev)
{
	return 0;
}

static const char *tca6418_get_group_name(struct pinctrl_dev *pctldev,
				      unsigned group)
{
	return "n/a";
}

static int tca6418_get_group_pins(struct pinctrl_dev *pctldev,
			       unsigned selector,
			       const unsigned **pins,
			       unsigned *num_pins)
{
	return -ENOTSUPP;
}

static int reserve_map(struct pinctrl_dev *pctldev,
		struct pinctrl_map **map, unsigned *reserved_maps,
		unsigned *num_maps, unsigned reserve)
{
	unsigned old_num = *reserved_maps;
	unsigned new_num = *num_maps + reserve;
	struct pinctrl_map *new_map;

	if (old_num >= new_num)
		return 0;

	new_map = krealloc(*map, sizeof(*new_map) * new_num, GFP_KERNEL);
	if (!new_map) {
		dev_err(pctldev->dev, "krealloc(map) failed\n");
		return -ENOMEM;
	}

	memset(new_map + old_num, 0, (new_num - old_num) * sizeof(*new_map));

	*map = new_map;
	*reserved_maps = new_num;
	return 0;
}

static int add_map_mux(struct pinctrl_dev *pctldev,
		struct pinctrl_map **map, unsigned *reserved_maps,
		unsigned *num_maps, const char *group,
		const char *function)
{
	if (WARN_ON(*num_maps == *reserved_maps))
		return -ENOSPC;

	(*map)[*num_maps].type = PIN_MAP_TYPE_MUX_GROUP;
	(*map)[*num_maps].data.mux.group = group;
	(*map)[*num_maps].data.mux.function = function;
	(*num_maps)++;

	return 0;
}

static int add_map_configs(struct pinctrl_dev *pctldev,
		struct pinctrl_map **map, unsigned *reserved_maps,
		unsigned *num_maps, const char *group,
		unsigned long *configs, unsigned num_configs,
		enum pinctrl_map_type type)
{
	unsigned long *dup_configs;

	if (WARN_ON(*num_maps == *reserved_maps))
		return -ENOSPC;

	dup_configs = kmemdup(configs, num_configs * sizeof(*dup_configs),
			      GFP_KERNEL);
	if (!dup_configs) {
		dev_err(pctldev->dev, "kmemdup(configs) failed\n");
		return -ENOMEM;
	}

	(*map)[*num_maps].type = type;
	(*map)[*num_maps].data.configs.group_or_pin = group;
	(*map)[*num_maps].data.configs.configs = dup_configs;
	(*map)[*num_maps].data.configs.num_configs = num_configs;
	(*num_maps)++;

	return 0;
}

#if 0
static int add_config(struct pinctrl_dev *pctldev,
		unsigned long **configs, unsigned *num_configs,
		unsigned long config)
{
	unsigned old_num = *num_configs;
	unsigned new_num = old_num + 1;
	unsigned long *new_configs;

	new_configs = krealloc(*configs, sizeof(*new_configs) * new_num,
			       GFP_KERNEL);
	if (!new_configs) {
		dev_err(pctldev->dev, "krealloc(configs) failed\n");
		return -ENOMEM;
	}

	new_configs[old_num] = config;

	*configs = new_configs;
	*num_configs = new_num;

	return 0;
}
#endif

static void tca6418_pinctrl_dt_free_map(struct pinctrl_dev *pctldev,
	      struct pinctrl_map *map, unsigned num_maps)
{
	int i;

	for (i = 0; i < num_maps; i++) {
		switch (map[i].type) {
		case PIN_MAP_TYPE_CONFIGS_GROUP:
		case PIN_MAP_TYPE_CONFIGS_PIN:
			kfree(map[i].data.configs.configs);
			break;
		default:
			break;
		}
	}
	kfree(map);
}

static int tca6418_pinctrl_dt_subnode_to_map(struct pinctrl_dev *pctldev,
		struct device_node *np, struct pinctrl_map **map,
		unsigned *reserved_maps, unsigned *num_maps,
		enum pinctrl_map_type type)
{
	int ret;
	const char *function;
	struct device *dev = pctldev->dev;
	unsigned long *configs = NULL;
	unsigned num_configs = 0;
	unsigned reserve;
	struct property *prop;
	const char *group;

	ret = of_property_read_string(np, "function", &function);
	if (ret < 0) {
		
		if (ret != -EINVAL)
			dev_err(dev, "could not parse property function\n");
		function = NULL;
	}

	ret = pinconf_generic_parse_dt_config(np, &configs, &num_configs);
	if (ret < 0) {
		dev_err(dev, "could not parse node property\n");
		return ret;
	}

	reserve = 0;
	if (function != NULL)
		reserve++;
	if (num_configs)
		reserve++;
	ret = of_property_count_strings(np, "pins");
	if (ret < 0) {
		dev_err(dev, "could not parse property pins\n");
		goto exit;
	}
	reserve *= ret;

	ret = reserve_map(pctldev, map, reserved_maps,
			num_maps, reserve);
	if (ret < 0)
		goto exit;

	of_property_for_each_string(np, "pins", prop, group) {
		if (function) {
			ret = add_map_mux(pctldev, map,
					reserved_maps, num_maps, group,
					function);
			if (ret < 0)
				goto exit;
		}

		if (num_configs) {
			ret = add_map_configs(pctldev, map,
					reserved_maps, num_maps, group, configs,
					num_configs, type);
			if (ret < 0)
				goto exit;
		}
	}
	ret = 0;

exit:
	kfree(configs);
	return ret;
}

static int tca6418_pinctrl_dt_node_to_map(struct pinctrl_dev *pctldev,
       struct device_node *np_config,
       struct pinctrl_map **map, unsigned *num_maps)
{
	unsigned reserved_maps;
	struct device_node *np;
	int ret;

	reserved_maps = 0;
	*map = NULL;
	*num_maps = 0;

	for_each_child_of_node(np_config, np) {
		ret = tca6418_pinctrl_dt_subnode_to_map(pctldev, np, map,
					&reserved_maps, num_maps, PIN_MAP_TYPE_CONFIGS_PIN);
		if (ret < 0) {
			tca6418_pinctrl_dt_free_map(pctldev, *map, *num_maps);
			return ret;
		}
	}
	return 0;
}

static void tca6418_dt_free_map(struct pinctrl_dev *pctldev,
	     struct pinctrl_map *map, unsigned num_maps)
{
	int idx;

	for (idx = 0; idx < num_maps; idx++) {
		if (map[idx].type == PIN_MAP_TYPE_MUX_GROUP) {
			kfree(map[idx].data.mux.function);
			if (!idx)
				kfree(map[idx].data.mux.group);
		} else if (map->type == PIN_MAP_TYPE_CONFIGS_GROUP) {
			kfree(map[idx].data.configs.configs);
			if (!idx)
				kfree(map[idx].data.configs.group_or_pin);
		}
	};

	kfree(map);
}

static const struct pinctrl_ops tca6418_pinctrl_ops = {
	.get_groups_count	= tca6418_get_groups_count,
	.get_group_name		= tca6418_get_group_name,
	.get_group_pins     = tca6418_get_group_pins,
	.dt_node_to_map		= tca6418_pinctrl_dt_node_to_map,
	.dt_free_map		= tca6418_dt_free_map,
};

static int tca6418_reg_bitop(struct tca6418_data *pdata, uint8_t regbase,
		int pin, int bitop_set)
{
	int ret;
	uint8_t rdata = 0;
	uint8_t reg = regbase + pin_offset(pin);
	int bit = pin_bit(pin);

	struct devref *dref = devref_get(pdata->devref);

	if (!dref)
		return -EAGAIN;

	mutex_lock(&pdata->reglock);

	ret = tca6418_readb(dref->client, reg, &rdata);
	if (!ret) {
		if (bitop_set)
			rdata |= 1 << bit;
		else
			rdata &= ~(1 << bit);
		ret = tca6418_writeb(dref->client, reg, &rdata);
	}

	mutex_unlock(&pdata->reglock);
	devref_put(dref);

	return ret;
}

static uint8_t tca6418_reg_bit(struct tca6418_data *pdata, uint8_t regbase,
		int pin)
{
	uint8_t rdata = 0;
	uint8_t reg = regbase + pin_offset(pin);
	int bit = pin_bit(pin);

	struct devref *dref = devref_get(pdata->devref);

	if (!dref)
		return -EAGAIN;

	mutex_lock(&pdata->reglock);

	tca6418_readb(dref->client, reg, &rdata);

	mutex_unlock(&pdata->reglock);
	devref_put(dref);

	return (rdata >> bit) & 0x1;
}

static int tca6418_pmux_get_functions_count(struct pinctrl_dev *pctldev)
{
	return 0;
}

static const char *tca6418_pmux_get_function_name(struct pinctrl_dev *pctldev,
					       unsigned selector)
{
	return "n/a";
}

static int tca6418_pmux_get_function_groups(struct pinctrl_dev *pctldev,
					 unsigned selector,
					 const char * const **groups,
					 unsigned * const num_groups)
{
	return 0;
}

static int tca6418_pinmux_enable(struct pinctrl_dev *pctldev,
			       unsigned function,
			       unsigned group)
{
	return -ENOTSUPP;
}

static const struct pinmux_ops tca6418_pinmux_ops = {
	.get_functions_count = tca6418_pmux_get_functions_count,
	.get_function_name = tca6418_pmux_get_function_name,
	.get_function_groups = tca6418_pmux_get_function_groups,
	.enable = tca6418_pinmux_enable,
};

static int tca6418_pinconf_cfg_get(struct pinctrl_dev *pctldev,
				unsigned pin,
				unsigned long *config)
{
	int pulldown, input_en, output;
	struct tca6418_data *pdata = pinctrl_dev_get_drvdata(pctldev);
	enum pin_config_param param = pinconf_to_config_param(*config);

	pulldown = !(tca6418_reg_bit(pdata,
			TCA6418E_REGBASE_PULLDOWN_DISABLE, pin));
	input_en = !(tca6418_reg_bit(pdata,
			TCA6418E_REGBASE_OUTPUT_ENABLE, pin));
	output = tca6418_reg_bit(pdata,
			TCA6418E_REGBASE_DAT_OUT, pin);

	if (param == PIN_CONFIG_BIAS_PULL_DOWN && pulldown)
		return 0;
	if (param == PIN_CONFIG_BIAS_DISABLE && !pulldown)
		return 0;
	if (param == PIN_CONFIG_INPUT_ENABLE && input_en)
		return 0;
	if (param == PIN_CONFIG_OUTPUT && !input_en) {
		*config = pinconf_to_config_packed(PIN_CONFIG_OUTPUT, output);
		return 0;
	}

	return -ENOTSUPP;
}

static int tca6418_pinconf_cfg_set_pin(struct tca6418_data *pdata,
		unsigned pin, enum pin_config_param param, unsigned int arg)
{
	int ret;

	switch (param) {
	case PIN_CONFIG_BIAS_DISABLE:
		ret = tca6418_reg_bitop(pdata,
				TCA6418E_REGBASE_PULLDOWN_DISABLE, pin, 1);
		break;
	case PIN_CONFIG_BIAS_PULL_DOWN:
		ret = tca6418_reg_bitop(pdata,
				TCA6418E_REGBASE_PULLDOWN_DISABLE, pin, 0);
		break;
	case PIN_CONFIG_OUTPUT:
		ret = tca6418_reg_bitop(pdata,
				TCA6418E_REGBASE_DAT_OUT, pin, arg ? 1 : 0);
		if (ret)
			break;
		arg = 0;
		
	case PIN_CONFIG_INPUT_ENABLE:
		ret = tca6418_reg_bitop(pdata,
				TCA6418E_REGBASE_OUTPUT_ENABLE, pin, arg ? 0 : 1);
		break;
	default:
		return -ENOTSUPP;
	}

	return ret;
}

static int tca6418_pinconf_cfg_set(struct pinctrl_dev *pctldev, unsigned int pin,
				unsigned long config)
{
	int ret;
	struct tca6418_data *pdata = pinctrl_dev_get_drvdata(pctldev);
	enum pin_config_param param = pinconf_to_config_param(config);
	unsigned int arg = pinconf_to_config_argument(config);

	ret = tca6418_pinconf_cfg_set_pin(pdata, pin, param, arg);
	if (ret)
		return ret;

	return 0;
}

static const struct pinconf_ops tca6418_pinconf_ops = {
	.is_generic = true,
	.pin_config_get = tca6418_pinconf_cfg_get,
	.pin_config_set = tca6418_pinconf_cfg_set,
	.pin_config_config_dbg_show = pinconf_generic_dump_config,
};

static struct pinctrl_desc tca6418_pinctrl_desc = {
	.name = "tca6418_pinctrl",
	.pins = tca6418_pins,
	.npins = ARRAY_SIZE(tca6418_pins),
	.pctlops = &tca6418_pinctrl_ops,
	.pmxops = &tca6418_pinmux_ops,
	.confops = &tca6418_pinconf_ops,
	.owner = THIS_MODULE,
};

static int tca6418_gpio_request(struct gpio_chip *chip, unsigned offset)
{
	return pinctrl_request_gpio(chip->base + offset);
}

static void tca6418_gpio_free(struct gpio_chip *chip, unsigned offset)
{
	pinctrl_free_gpio(chip->base + offset);
}

static int tca6418_gpio_direction_input(struct gpio_chip *chip,
		unsigned offset)
{
	struct tca6418_data *pdata = container_of(chip, struct tca6418_data, gpioc);
	int pin = offset;

	return tca6418_reg_bitop(pdata,
			TCA6418E_REGBASE_OUTPUT_ENABLE, pin, 0);
}

static int tca6418_gpio_direction_output(struct gpio_chip *chip,
		unsigned offset, int value)
{
	struct tca6418_data *pdata = container_of(chip, struct tca6418_data, gpioc);
	int pin = offset;

	tca6418_reg_bitop(pdata,
			TCA6418E_REGBASE_DAT_OUT, pin, value ? 1 : 0);

	return tca6418_reg_bitop(pdata,
			TCA6418E_REGBASE_OUTPUT_ENABLE, pin, 1);
}

static int tca6418_gpio_get(struct gpio_chip *chip, unsigned offset)
{
	struct tca6418_data *pdata = container_of(chip, struct tca6418_data, gpioc);
	int pin = offset;

	return tca6418_reg_bit(pdata,
			TCA6418E_REGBASE_DAT_STAT, pin);
}

static void tca6418_gpio_set(struct gpio_chip *chip, unsigned offset, int value)
{
	struct tca6418_data *pdata = container_of(chip, struct tca6418_data, gpioc);
	int pin = offset;

	tca6418_reg_bitop(pdata,
			TCA6418E_REGBASE_DAT_OUT, pin, value ? 1 : 0);
}

static void tca6418_gpio_dbg_show(struct seq_file *s, struct gpio_chip *chip)
{
	int i;
	struct tca6418_data *pdata = container_of(chip, struct tca6418_data, gpioc);

	for (i = 0; i < ARRAY_SIZE(tca6418_pins); i++) {
		const struct pinctrl_pin_desc *desc = &tca6418_pins[i];
		int pin = desc->number;

		seq_printf(s,
			"%7.s: input=%d output=%d output_enable=%d pulldown_disable=%d\n",
			desc->name,
			tca6418_reg_bit(pdata,
					TCA6418E_REGBASE_DAT_STAT, pin),
			tca6418_reg_bit(pdata,
					TCA6418E_REGBASE_DAT_OUT, pin),
			tca6418_reg_bit(pdata,
					TCA6418E_REGBASE_OUTPUT_ENABLE, pin),
			tca6418_reg_bit(pdata,
					TCA6418E_REGBASE_PULLDOWN_DISABLE, pin));
	}
}

static struct gpio_chip tca6418_chip = {
	.direction_input  = tca6418_gpio_direction_input,
	.direction_output = tca6418_gpio_direction_output,
	.get              = tca6418_gpio_get,
	.set              = tca6418_gpio_set,
	.dbg_show         = tca6418_gpio_dbg_show,
	.request          = tca6418_gpio_request,
	.free             = tca6418_gpio_free,
};

static int tca6418_pinctrl_probe(struct platform_device *pdev)
{
	struct tca6418_data *pdata;
	int ret;
	int ret_gpiochip_remove;
	int io_ext_rst_gpio;
	struct pinctrl *init_pinctrl;
	struct pinctrl_state *set_state;

	dev_info(&pdev->dev, "Probing tca6418 pinctrl driver\n");

	pdata = devm_kzalloc(&pdev->dev, sizeof(*pdata), GFP_KERNEL);
	if (!pdata)
		return -ENOMEM;

	mutex_init(&pdata->reglock);
	pdata->devref = find_devref_by_node(pdev->dev.of_node);
	if (!pdata->devref) {
		dev_warn(&pdev->dev, "No available devref found, defer probe\n");
		ret = -EPROBE_DEFER;
		goto fail_devref;
	}

	pdata->pctrl = pinctrl_register(&tca6418_pinctrl_desc, &pdev->dev, pdata);
	if (IS_ERR(pdata->pctrl)) {
		dev_err(&pdev->dev, "Couldn't register pinctrl driver\n");
		ret = PTR_ERR(pdata->pctrl);
		goto fail_pctrl;
	}

	memcpy(&pdata->gpioc, &tca6418_chip, sizeof(pdata->gpioc));
	pdata->gpioc.dev = &pdev->dev;
	pdata->gpioc.base = -1;
	pdata->gpioc.ngpio = tca6418_pinctrl_desc.npins;
	pdata->gpioc.label = tca6418_pinctrl_desc.name;
	pdata->gpioc.owner = THIS_MODULE;
	pdata->gpioc.of_node = pdev->dev.of_node;

	ret = gpiochip_add(&pdata->gpioc);
	if (ret) {
		dev_err(&pdev->dev, "Failed register gpiochip\n");
		goto fail_gpioc;
	}

	ret = gpiochip_add_pin_range(&pdata->gpioc,
			dev_name(&pdev->dev),
			0,
			0,
			pdata->gpioc.ngpio);
	if (ret) {
		dev_err(&pdev->dev, "Failed to add pin range\n");
		goto fail_gpioc_pins;
	}

	platform_set_drvdata(pdev, pdata);

	io_ext_rst_gpio = of_get_named_gpio(pdev->dev.of_node, "io_ext_rst", 0);
	dev_info(&pdev->dev, "io_ext_rst_gpio: %d\n", io_ext_rst_gpio);

	if (io_ext_rst_gpio < 0)
		return io_ext_rst_gpio;

	ret = gpio_request(io_ext_rst_gpio, "IO_EXT_RST#");
	if (ret < 0)
		return ret;

	gpio_direction_output(io_ext_rst_gpio, 1);
	msleep(1);
	
	init_pinctrl = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR(init_pinctrl)) {
		if (PTR_ERR(init_pinctrl) == -EPROBE_DEFER)
			dev_err(&pdev->dev, "tca6418 init_pinctrl EPROBE_DEFER !!\n");

		return PTR_ERR(init_pinctrl);
	}

	dev_info(&pdev->dev, "tca6418 Init MSM GPIO pins\n");

	set_state = pinctrl_lookup_state(init_pinctrl, PINCTRL_STATE_DEFAULT);
	if (IS_ERR(set_state)) {
		dev_err(&pdev->dev, "tca6418 Lookup init pinctrl gpio state error\n");
	}
	ret = pinctrl_select_state(init_pinctrl, set_state);
	if (ret) {
		dev_err(&pdev->dev, "tca6418 Set init pinctrl msm gpio state error :%d\n", ret);
	}

	dev_info(&pdev->dev, "Probed tca6418 pinctrl driver\n");
	return 0;

fail_gpioc_pins:
	ret_gpiochip_remove = gpiochip_remove(&pdata->gpioc);
fail_gpioc:
	pinctrl_unregister(pdata->pctrl);
fail_pctrl:
fail_devref:
	devm_kfree(&pdev->dev, pdata);
	return ret;
}

static int tca6418_pinctrl_remove(struct platform_device *pdev)
{
	struct tca6418_data *pdata = platform_get_drvdata(pdev);
	int ret_gpiochip_remove;

	ret_gpiochip_remove = gpiochip_remove(&pdata->gpioc);
	pinctrl_unregister(pdata->pctrl);
	devm_kfree(&pdev->dev, pdata);
	return 0;
}

static const struct of_device_id tca6418_pinctrl_of_match[] = {
	{ .compatible = "ti,tca6418-pinctrl", },
	{ },
};

static struct platform_driver tca6418_pinctrl_driver = {
	.driver = {
		.name = "tca6418-pinctrl",
		.owner = THIS_MODULE,
		.of_match_table = tca6418_pinctrl_of_match,
	},
	.probe = tca6418_pinctrl_probe,
	.remove = tca6418_pinctrl_remove,
};
module_platform_driver(tca6418_pinctrl_driver);

static int tca6418_i2c_probe(struct i2c_client *client,
		const struct i2c_device_id *id)
{
	const __be32 *pprop;
	struct device_node *pnode;
	struct devref *dref;

	dev_info(&client->dev, "Probing tca6418 i2c driver\n");

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C)) {
		dev_err(&client->dev, "i2c_check_functionality error\n");
		return -EINVAL;
	}

	pprop = of_get_property(client->dev.of_node, "pinctrl", NULL);
	if (!pprop) {
		dev_err(&client->dev, "Couldn't get property `pinctrl'\n");
		return -EINVAL;
	}

	pnode = of_find_node_by_phandle(be32_to_cpup(pprop));
	if (!pnode) {
		dev_err(&client->dev, "Couldn't find phandle\n");
		return -EINVAL;
	}

	
	pprop = of_get_property(pnode, "i2c-client", NULL);
	if (!pprop || client->dev.of_node != of_find_node_by_phandle(be32_to_cpup(pprop))) {
		dev_err(&client->dev, "Couldn't get a paired i2c-client\n");
		return -EINVAL;
	}

	dref = register_devref(client, pnode);
	if (IS_ERR(dref)) {
		dev_err(&client->dev, "failed to register_devref: err=%ld\n",
				PTR_ERR(dref));
		return PTR_ERR(dref);
	}

	i2c_set_clientdata(client, dref);

	dev_info(&client->dev, "Probed tca6418 i2c driver\n");
	return 0;
}

static int tca6418_i2c_remove(struct i2c_client *client)
{
	struct devref *dref = i2c_get_clientdata(client);

	BUG_ON(!dref);
	unregister_devref(dref);
	return 0;
}

static const struct i2c_device_id tca6418_i2c_id[] = {
	{ TCA6418_I2C_NAME, 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, tca6418_i2c_id);

#ifdef CONFIG_OF
static const struct of_device_id tca6418_i2c_match_table[] = {
	{.compatible = "ti,tca6418-i2c" },
	{},
};
#else
#define tca6418_i2c_match_table NULL
#endif 

static struct i2c_driver tca6418_i2c_driver = {
	.driver = {
		.name		= TCA6418_I2C_NAME,
		.owner		= THIS_MODULE,
		.of_match_table = tca6418_i2c_match_table,
	},
	.probe		= tca6418_i2c_probe,
	.remove		= tca6418_i2c_remove,
	.id_table	= tca6418_i2c_id,
};
module_i2c_driver(tca6418_i2c_driver);
