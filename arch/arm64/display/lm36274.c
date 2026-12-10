#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/lm36274.h>

struct lm36274_data {
	struct mutex lock;
	struct work_struct work;
	int brightness;
	bool enable;
};

struct i2c_dev_info {
	uint8_t	dev_addr;
	struct i2c_client *client;
};

int lm36274_probe(struct i2c_client *client, const struct i2c_device_id *id);

struct lm36274_data *lm36274_drvdata;

struct i2c_client *lm36274_client = NULL;

struct i2c_dev_info lm36274_addresses[] = {
	I2C_DEV_INFO(LM36274_I2C_ADDRESS)
};

const struct i2c_device_id lm36274_id[] = {
	{"lm36274", 0}
};

struct of_device_id lm36274_match_table[] = {
	{.compatible = "ti,lm36274",}
};

struct i2c_driver lm36274_i2c_driver = {
	.driver = {
		.owner          = THIS_MODULE,
		.name           = "lm36274",
		.of_match_table = lm36274_match_table,
	},
	.id_table = lm36274_id,
	.probe    = lm36274_probe,
	.command  = NULL,
};

int i2c_txdata(struct i2c_client *i2c, uint8_t *txData, int length)
{
	int ret = 0, retry = 10, i;
	struct i2c_msg msg[] = {
		{
			.addr = i2c->addr,
			.flags = 0,
			.buf = txData,
			.len = length,
		},
	};

	for (i = 0; i < retry; i++) {
		ret = i2c_transfer(i2c->adapter, msg, ARRAY_SIZE(msg));
		if (ret == ARRAY_SIZE(msg))
			break;
		else if (ret < 0) {
			dev_err(&i2c->dev, "[DISP] %s: transfer failed. retry: %d", __func__, i);
			usleep_range(2000, 4000);
		}
	}

	if (i == retry) {
		pr_err("i2c_write_block retry over %d times\n", i);
		return -EIO;
	}

	dev_vdbg(&i2c->dev, "TxData: len = %02x, addr = %02x data = %02x",
		length, txData[0], txData[1]);

	return 0;
}

int i2c_rxdata(struct i2c_client *i2c, uint8_t *rxData, int length)
{
	int ret = 0;
	struct i2c_msg msg[] = {
		{
			.addr = i2c->addr,
			.flags = 0,
			.buf = rxData,
			.len = 1,
		},
		{
			.addr = i2c->addr,
			.flags = I2C_M_RD,
			.buf = rxData,
			.len = length,
		},
	};
	uint8_t addr = rxData[0];

	ret = i2c_transfer(i2c->adapter, msg, ARRAY_SIZE(msg));
	if (ret < 0) {
		dev_err(&i2c->dev, "[DISP] %s: transfer failed!", __func__);
		return ret;
	} else if (ret != ARRAY_SIZE(msg)) {
		dev_err(&i2c->dev, "[DISP] %s: transfer failed (size error)!\n", __func__);
		return -ENXIO;
	}

	dev_vdbg(&i2c->dev, "[DISP] RxData: len = %02x, addr = %02x data = %02x",
		length, addr, rxData[0]);

	return ret;
}

void lm36274_read_bytes(int addr, uint8_t *data)
{
	if (i2c_rxdata(lm36274_client, data, 1) >= 0)
		pr_info("[DISP] %s: reg = 0x%x, value = 0x%x\n", __func__, addr, *data);
}

void lm36274_write_bytes(unsigned char addr, unsigned char value)
{
	uint8_t cmd[][2] = {{addr, value},};

	if (i2c_txdata(lm36274_client, cmd[0], 2))
		pr_err("[DISP] %s: i2c write failed! addr=0x%x, value=0x%x\n", __func__, addr, value);
}

void lm36274_set_brightness(int brightness)
{
	u8 lsb, msb;

	if (!lm36274_drvdata->enable) {
		pr_info("[DISP] %s: lm36274 is not enabled. ignore brightness %d\n", __func__, brightness);
		return;
	}

	
	lsb = brightness & 0x7;
	msb = (brightness & 0x7F8) >> 3;

	lm36274_write_bytes(LM36274_BRIGHTNESS_LSB_REG, lsb);
	lm36274_write_bytes(LM36274_BRIGHTNESS_MSB_REG, msb);
}

void lm36274_work(struct work_struct *work)
{
	mutex_lock(&lm36274_drvdata->lock);
	lm36274_set_brightness(lm36274_drvdata->brightness);
	mutex_unlock(&lm36274_drvdata->lock);
}

void lm36274_write_brightness(int brightness)
{
	lm36274_drvdata->brightness = brightness;
	schedule_work(&lm36274_drvdata->work);
}

void lm36274_enable(int enable)
{
	pr_info("%s: %s\n", __func__, enable ? "enable" : "disable");

	if (lm36274_drvdata->enable != enable) {
		if (enable) {
			
			lm36274_write_bytes(LM36274_BACKLIGHT_EN_REG, 0x1F);
			
			lm36274_write_bytes(LM36274_BACKLIGHT_CONFIG_1_REG, 0x69);
			lm36274_drvdata->enable = true;
		} else {
			
			lm36274_write_bytes(LM36274_BACKLIGHT_EN_REG, 0);
			
			lm36274_write_bytes(LM36274_BACKLIGHT_CONFIG_1_REG, 0x68);
			lm36274_drvdata->enable = false;
		}
	}
}

int lm36274_add_i2c(struct i2c_client *client)
{
	int idx = 0;

	lm36274_client = client;
	if (lm36274_client == NULL) {
		pr_err("%s: failed to get i2c adapter lm36274_client!\n", __func__);
		return -ENODEV;
	}

	for (idx = 0; idx < ARRAY_SIZE(lm36274_addresses); idx++) {
		if (idx == 0)
			lm36274_addresses[idx].client = client;
		else {
			lm36274_addresses[idx].client =
				i2c_new_dummy(client->adapter, lm36274_addresses[idx].dev_addr);

			if (lm36274_addresses[idx].client == NULL)
				return -ENODEV;
		}
	}

	return 0;
}

int lm36274_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int ret = 0;
	struct i2c_adapter *adapter = to_i2c_adapter(client->dev.parent);

	pr_info("%s\n", __func__);

	if (!i2c_check_functionality(adapter, I2C_FUNC_I2C)) {
		pr_err("%s: failed to i2c_check_functionality!\n", __func__);
		return -EIO;
	}

	if (!client->dev.of_node) {
		pr_err("%s: client->dev.of_node = NULL!\n", __func__);
		return -ENOMEM;
	}

	ret = lm36274_add_i2c(client);
	if (ret < 0) {
		pr_err("%s: failed to lm36274_add_i2c! ret=%d\n", __func__, ret);
		return ret;
	}

	lm36274_drvdata = kzalloc(sizeof(struct lm36274_data), GFP_KERNEL);
	if (!lm36274_drvdata) {
		pr_err("%s : kzalloc failed\n", __func__);
		return -ENOMEM;
	}

	
	lm36274_drvdata->enable = true;
	mutex_init(&lm36274_drvdata->lock);
	INIT_WORK(&lm36274_drvdata->work, lm36274_work);

	return 0;
}

int lm36274_init(void)
{
	int ret = 0;

	ret = i2c_add_driver(&lm36274_i2c_driver);
	if (ret < 0)
		pr_err("%s: failed to register i2c driver! ret=%d\n", __func__, ret);

	return ret;
}
