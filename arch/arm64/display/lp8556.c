#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/lp8556.h>
#include <linux/htc_flashlight.h>

struct lp8556_data {
	struct mutex lock;
	struct work_struct brightness_work;
	int brightness;
	bool enable;

	
	struct htc_flashlight_dev flash_dev;
	struct delayed_work flash_work;
	int current_ua;
	bool flash_enabled;
};

struct i2c_dev_info {
	uint8_t	dev_addr;
	struct i2c_client *client;
};

int lp8556_probe(struct i2c_client *client, const struct i2c_device_id *id);

struct lp8556_data *lp8556_drvdata;

struct i2c_client *lp8556_client = NULL;

struct i2c_dev_info lp8556_addresses[] = {
	I2C_DEV_INFO(LP8556_I2C_ADDRESS)
};

const struct i2c_device_id lp8556_id[] = {
	{"lp8556", 0}
};

struct of_device_id lp8556_match_table[] = {
	{.compatible = "ti,lp8556",}
};

struct i2c_driver lp8556_i2c_driver = {
	.driver = {
		.owner          = THIS_MODULE,
		.name           = "lp8556",
		.of_match_table = lp8556_match_table,
	},
	.id_table = lp8556_id,
	.probe    = lp8556_probe,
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

void lp8556_read_bytes(int addr, uint8_t *data)
{
	if (i2c_rxdata(lp8556_client, data, 1) >= 0) {
		if (addr == 0 || addr == 1)
			pr_info("[DISP] %s: reg = 0x%x, value = 0x%x\n", __func__, addr, *data);
		else
			pr_info("[DISP] %s: EPROM = 0x%x, value = 0x%x\n", __func__, addr, *data);
	}
}

void lp8556_write_bytes(unsigned char addr, unsigned char value)
{
	uint8_t cmd[][2] = {{addr, value},};

	if (i2c_txdata(lp8556_client, cmd[0], 2))
		pr_err("[DISP] %s: i2c write failed! addr=0x%x, value=0x%x\n", __func__, addr, value);
}

void lp8556_enter_aod(void)
{
	pr_debug("%s ++\n", __func__);
	
	lp8556_write_bytes(LP8556_LED_STRING_EN_REG, 0x0C);
}

void lp8556_exit_aod(void)
{
	pr_debug("%s ++\n", __func__);
	
	lp8556_write_bytes(LP8556_LED_STRING_EN_REG, 0x3F);
}


void lp8556_set_brightness(int brightness)
{
	static bool bl_enabled = true;

	if (!lp8556_drvdata->enable) {
		pr_info("[DISP] %s: lp8556 is not enabled. ignore brightness %d\n", __func__, brightness);
		return;
	}

	
	lp8556_write_bytes(LP8556_FULLBRIGHT_LSB_REG, brightness & 0xFF);
	lp8556_write_bytes(LP8556_FULLBRIGHT_MSB_REG, (brightness >> 8) & 0xF);

	
	if (brightness && !bl_enabled) {
		lp8556_write_bytes(LP8556_DEVICE_CTRL_REG, 0x87);
		bl_enabled = true;
	} else if (!brightness && bl_enabled) {
		lp8556_write_bytes(LP8556_DEVICE_CTRL_REG, 0x00);
		bl_enabled = false;
	}
}

void lp8556_brightness_work(struct work_struct *work)
{
	mutex_lock(&lp8556_drvdata->lock);
	lp8556_set_brightness(lp8556_drvdata->brightness);
	mutex_unlock(&lp8556_drvdata->lock);
}

void lp8556_write_brightness(int brightness)
{
	if (lp8556_drvdata->flash_enabled)
		return;

	lp8556_drvdata->brightness = brightness;
	schedule_work(&lp8556_drvdata->brightness_work);
}

static int lp8556_flash_enable_locked(int enable, int duration)
{
	int rc = 0;

	if (enable) {
		if (lp8556_drvdata->flash_enabled) {
			pr_info("%s: already enabled\n", __func__);
			rc = -EBUSY;
			goto exit;
		}

		
		if (lp8556_drvdata->current_ua == 20000) {
			lp8556_write_bytes(LP8556_FULLBRIGHT_LSB_REG, 0xAA);
			lp8556_write_bytes(LP8556_FULLBRIGHT_MSB_REG, 0xA);
			pr_info("%s: enable flashlight for %d ms\n", __func__, duration);
		} else {
			pr_info("%s: only support 20mA for flashlight\n", __func__);
			goto exit;
		}

		schedule_delayed_work(&lp8556_drvdata->flash_work, msecs_to_jiffies(duration));
	} else {
		
		lp8556_write_bytes(LP8556_FULLBRIGHT_LSB_REG, lp8556_drvdata->brightness & 0xFF);
		lp8556_write_bytes(LP8556_FULLBRIGHT_MSB_REG, (lp8556_drvdata->brightness >> 8) & 0xF);
		pr_info("%s: disable flashlight and restore brightness %d\n",
			__func__, lp8556_drvdata->brightness);
	}

	lp8556_drvdata->flash_enabled = enable;

exit:
	return rc;
}

static int lp8556_flash_enable(int enable, int duration)
{
	int rc = 0;

	if (!enable)
		cancel_delayed_work_sync(&lp8556_drvdata->flash_work);

	mutex_lock(&lp8556_drvdata->lock);
	rc = lp8556_flash_enable_locked(enable, duration);
	mutex_unlock(&lp8556_drvdata->lock);

	return rc;
}

static void lp8556_flash_off_work(struct work_struct *work)
{
	mutex_lock(&lp8556_drvdata->lock);
	lp8556_flash_enable_locked(0, 0);
	mutex_unlock(&lp8556_drvdata->lock);
}

static int lp8556_torch_mode(struct htc_flashlight_dev *fl_dev, int mode1, int mode2)
{
	const int max_torch_ms = 3000;

	lp8556_drvdata->current_ua = 20000;
	
	return lp8556_flash_enable(mode1, max_torch_ms);
}

bool lp8556_flash_get(void)
{
	return lp8556_drvdata->flash_enabled;
}

void lp8556_flash_set(int enable, int duration, int current_ua)
{
	lp8556_drvdata->current_ua = current_ua;
	lp8556_flash_enable(enable, duration);
}

void lp8556_reg_init(void)
{
	
	lp8556_write_bytes(LP8556_DEVICE_CTRL_REG, 0x80);
	
	lp8556_write_bytes(LP8556_FULLBRIGHT_LSB_REG, 0x00);
	
	lp8556_write_bytes(LP8556_FULLBRIGHT_MSB_REG, 0x00);
	
	lp8556_write_bytes(LP8556_LED_STRING_EN_REG, 0x3F);
	
	lp8556_write_bytes(LP8556_EPROM_CFG1_REG, 0xAF);
	
	lp8556_write_bytes(LP8556_EPROM_CFG2_REG, 0x20);
	
	lp8556_write_bytes(LP8556_EPROM_CFG3_REG, 0x4A);
	
	lp8556_write_bytes(LP8556_EPROM_CFG4_REG, 0x32);
	
	lp8556_write_bytes(LP8556_EPROM_CFG7_REG, 0xF4);
	
	lp8556_write_bytes(LP8556_EPROM_CFG8_REG, 0x60);
	
	lp8556_write_bytes(LP8556_EPROM_CFG9_REG, 0x24);
	
	lp8556_write_bytes(LP8556_DEVICE_CTRL_REG, 0x87);
}

void lp8556_enable(int enable)
{
	pr_info("%s: %s\n", __func__, enable ? "enable" : "disable");

	if (lp8556_drvdata->enable != enable) {
		if (enable) {
			lp8556_reg_init();
			lp8556_drvdata->enable = true;
		} else {
			
			lp8556_write_bytes(LP8556_DEVICE_CTRL_REG, 0x00);
			lp8556_drvdata->enable = false;
		}
	}
}

int lp8556_add_i2c(struct i2c_client *client)
{
	int idx = 0;

	lp8556_client = client;
	if (lp8556_client == NULL) {
		pr_err("%s: failed to get i2c adapter lp8556_client!\n", __func__);
		return -ENODEV;
	}

	for (idx = 0; idx < ARRAY_SIZE(lp8556_addresses); idx++) {
		if (idx == 0)
			lp8556_addresses[idx].client = client;
		else {
			lp8556_addresses[idx].client =
				i2c_new_dummy(client->adapter, lp8556_addresses[idx].dev_addr);

			if (lp8556_addresses[idx].client == NULL)
				return -ENODEV;
		}
	}

	return 0;
}

int lp8556_probe(struct i2c_client *client, const struct i2c_device_id *id)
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

	ret = lp8556_add_i2c(client);
	if (ret < 0) {
		pr_err("%s: failed to lp8556_add_i2c! ret=%d\n", __func__, ret);
		return ret;
	}

	lp8556_drvdata = kzalloc(sizeof(struct lp8556_data), GFP_KERNEL);
	if (!lp8556_drvdata) {
		pr_err("%s: kzalloc failed\n", __func__);
		return -ENOMEM;
	}

	
	lp8556_drvdata->enable = true;
	mutex_init(&lp8556_drvdata->lock);
	INIT_WORK(&lp8556_drvdata->brightness_work, lp8556_brightness_work);

	if (lp8556_drvdata->flash_dev.id <= 0) {
		INIT_DELAYED_WORK(&lp8556_drvdata->flash_work, lp8556_flash_off_work);
		lp8556_drvdata->flash_dev.id = 1;
		
		lp8556_drvdata->flash_dev.torch_func = lp8556_torch_mode;

		if (register_htc_flashlight(&lp8556_drvdata->flash_dev)) {
			pr_err("%s: register htc_flashlight failed!\n", __func__);
			lp8556_drvdata->flash_dev.id = -1;
		}
	}

	return 0;
}

int lp8556_init(void)
{
	int ret = 0;

	ret = i2c_add_driver(&lp8556_i2c_driver);
	if (ret < 0)
		pr_err("%s: failed to register i2c driver! ret=%d\n", __func__, ret);

	return ret;
}
