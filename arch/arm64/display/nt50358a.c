#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/nt50358a.h>

struct i2c_dev_info {
	uint8_t	dev_addr;
	struct i2c_client *client;
};

int nt50358a_probe(struct i2c_client *client, const struct i2c_device_id *id);

struct i2c_client *nt50358a_client = NULL;

struct i2c_dev_info nt50358a_addresses[] = {
	I2C_DEV_INFO(NT50358A_I2C_ADDRESS)
};

const struct i2c_device_id nt50358a_id[] = {
	{"nt50358a", 0}
};

struct of_device_id nt50358a_match_table[] = {
	{.compatible = "novatek,nt50358a",}
};

struct i2c_driver nt50358a_i2c_driver = {
	.driver = {
		.owner          = THIS_MODULE,
		.name           = "nt50358a",
		.of_match_table = nt50358a_match_table,
	},
	.id_table = nt50358a_id,
	.probe    = nt50358a_probe,
	.command  = NULL,
};

int nt50358a_i2c_txdata(struct i2c_client *i2c, uint8_t *txData, int length)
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

int nt50358a_i2c_rxdata(struct i2c_client *i2c, uint8_t *rxData, int length)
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

void nt50358a_read_bytes(int addr, uint8_t *data)
{
	if (nt50358a_i2c_rxdata(nt50358a_client, data, 1) >= 0)
			pr_info("[DISP] %s: reg = 0x%x, value = 0x%x\n", __func__, addr, *data);
}

void nt50358a_write_bytes(unsigned char addr, unsigned char value)
{
	uint8_t cmd[][2] = {{addr, value},};

	if (nt50358a_i2c_txdata(nt50358a_client, cmd[0], 2))
		pr_err("[DISP] %s: i2c write failed! addr=0x%x, value=0x%x\n", __func__, addr, value);
}

int nt50358a_add_i2c(struct i2c_client *client)
{
	int idx = 0;

	nt50358a_client = client;
	if (nt50358a_client == NULL) {
		pr_err("%s: failed to get i2c adapter nt50358a_client!\n", __func__);
		return -ENODEV;
	}

	for (idx = 0; idx < ARRAY_SIZE(nt50358a_addresses); idx++) {
		if (idx == 0)
			nt50358a_addresses[idx].client = client;
		else {
			nt50358a_addresses[idx].client =
				i2c_new_dummy(client->adapter, nt50358a_addresses[idx].dev_addr);

			if (nt50358a_addresses[idx].client == NULL)
				return -ENODEV;
		}
	}

	return 0;
}

int nt50358a_probe(struct i2c_client *client, const struct i2c_device_id *id)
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

	ret = nt50358a_add_i2c(client);
	if (ret < 0) {
		pr_err("%s: failed to nt50358a_add_i2c! ret=%d\n", __func__, ret);
		return ret;
	}

	return 0;
}

int nt50358a_init(void)
{
	int ret = 0;

	ret = i2c_add_driver(&nt50358a_i2c_driver);
	if (ret < 0)
		pr_err("%s: failed to register i2c driver! ret=%d\n", __func__, ret);

	return ret;
}
