#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/lp8556.h>
#include <linux/nt50358a.h>
#include <asm/debug_display.h>
#include "../../../drivers/video/msm/mdss/mdss_dsi.h"
#include "../../../drivers/video/msm/mdss/mdss_htc_util.h"

struct dsi_power_data {
	uint32_t sysrev;         
	struct regulator *vci; 	 
	int avddp5v; 
	int aveen5v; 
	int lp8556_hwen; 

	int rst_post_off_sleep;
	int avddp5v_post_on_sleep;
	int avddp5v_pre_off_sleep;
	int aveen5v_post_on_sleep;
	int aveen5v_pre_off_sleep;
	int lp8556_hwen_post_on_sleep;
};

static int htc_hay_regulator_init(struct platform_device *pdev)
{
	int ret = 0;
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dsi_power_data *pwrdata = NULL;
	u32 tmp = 0;

	PR_DISP_INFO("%s\n", __func__);

	if (!pdev) {
		PR_DISP_ERR("%s: invalid input\n", __func__);
		return -EINVAL;
	}

	ctrl_pdata = platform_get_drvdata(pdev);
	if (!ctrl_pdata) {
		PR_DISP_ERR("%s: invalid driver data\n", __func__);
		return -EINVAL;
	}

	pwrdata = devm_kzalloc(&pdev->dev,
				sizeof(struct dsi_power_data), GFP_KERNEL);
	if (!pwrdata) {
		PR_DISP_ERR("%s: FAILED to alloc pwrdata\n", __func__);
		return -ENOMEM;
	}

	ctrl_pdata->dsi_pwrctrl_data = pwrdata;

	pwrdata->vci = devm_regulator_get(&pdev->dev, "vdd");
	if (IS_ERR(pwrdata->vci)) {
		PR_DISP_ERR("%s: could not get vdda vreg, rc=%ld\n",
			__func__, PTR_ERR(pwrdata->vci));
		pwrdata->vci = 0;
	} else {
		
		ret = regulator_set_voltage(pwrdata->vci, 3000000, 3000000);
		if (ret) {
			PR_DISP_ERR("%s: set voltage failed on vdda vreg, rc=%d\n",
			__func__, ret);
			return ret;
		}
	}

	ret = of_property_read_u32(pdev->dev.of_node,"htc,rst-post-off-sleep", &tmp);
	pwrdata->rst_post_off_sleep = (!ret ? tmp : 0);
	PR_DISP_INFO("%s rst_post_off_sleep=%d\n", __func__,
							pwrdata->rst_post_off_sleep);

	pwrdata->avddp5v = of_get_named_gpio(pdev->dev.of_node,
						"htc,avddp5v-gpio", 0);
	if (!gpio_is_valid(pwrdata->avddp5v)) {
		pr_err("%s pwrdata->avddp5v fail\n", __func__);
		pwrdata->avddp5v = 0;
	} else {
		ret = of_property_read_u32(pdev->dev.of_node,"htc,avddp5v-post-on-sleep", &tmp);
		pwrdata->avddp5v_post_on_sleep = (!ret ? tmp : 0);

		ret = of_property_read_u32(pdev->dev.of_node,"htc,avddp5v-pre-off-sleep", &tmp);
		pwrdata->avddp5v_pre_off_sleep = (!ret ? tmp : 0);
		PR_DISP_INFO("%s avddp5v_post_on_sleep=%d,avddp5v_pre_off_sleep=%d\n", __func__,
					pwrdata->avddp5v_post_on_sleep,
					pwrdata->avddp5v_pre_off_sleep);
	}

	pwrdata->aveen5v = of_get_named_gpio(pdev->dev.of_node,
						"htc,aveen5v-gpio", 0);
	if (!gpio_is_valid(pwrdata->aveen5v)) {
		pr_err("%s pwrdata->aveen5v fail\n", __func__);
		pwrdata->aveen5v = 0;
	} else {
		ret = of_property_read_u32(pdev->dev.of_node,"htc,aveen5v-post-on-sleep", &tmp);
		pwrdata->aveen5v_post_on_sleep = (!ret ? tmp : 0);

		ret = of_property_read_u32(pdev->dev.of_node,"htc,aveen5v-pre-off-sleep", &tmp);
		pwrdata->aveen5v_pre_off_sleep = (!ret ? tmp : 0);
		PR_DISP_INFO("%s aveen5v_post_on_sleep=%d,aveen5v_pre_off_sleep=%d\n", __func__,
					pwrdata->aveen5v_post_on_sleep,
					pwrdata->aveen5v_pre_off_sleep);
	}

	pwrdata->lp8556_hwen = of_get_named_gpio(pdev->dev.of_node,
						"htc,lp8556-hwen-gpio", 0);
	if (!gpio_is_valid(pwrdata->lp8556_hwen)) {
		pr_err("%s pwrdata->lp8556_hwen fail\n", __func__);
		pwrdata->lp8556_hwen = 0;
	} else {
		ret = of_property_read_u32(pdev->dev.of_node,"htc,lp8556-hwen-post-on-sleep", &tmp);
		pwrdata->lp8556_hwen_post_on_sleep = (!ret ? tmp : 0);

		PR_DISP_INFO("%s lp8556_hwen_post_on_sleep=%d\n", __func__,
					pwrdata->lp8556_hwen_post_on_sleep);
	}

	return 0;
}

static int htc_hay_regulator_deinit(struct platform_device *pdev)
{
	
	return 0;
}

void htc_hay_panel_reset(struct mdss_panel_data *pdata, int enable)
{
	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dsi_power_data *pwrdata = NULL;
	struct mdss_panel_info *pinfo = NULL;
	int i;

	if (pdata == NULL) {
		PR_DISP_ERR("%s: Invalid input data\n", __func__);
		return;
	}

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata, panel_data);
	if (enable && (mdss_dsi_is_right_ctrl(ctrl_pdata) &&
		mdss_dsi_is_hw_config_split(ctrl_pdata->shared_data))) {
		pr_info("%s not need for dsi right!\n", __func__);
		return;
	}
	if (!enable && (mdss_dsi_is_left_ctrl(ctrl_pdata) &&
		mdss_dsi_is_hw_config_split(ctrl_pdata->shared_data))) {
		pr_info("%s not need for dsi left!\n", __func__);
		return;
	}

	pwrdata = ctrl_pdata->dsi_pwrctrl_data;
	pinfo = &ctrl_pdata->panel_data.panel_info;

	if (!gpio_is_valid(ctrl_pdata->rst_gpio)) {
		PR_DISP_DEBUG("%s:%d, reset line not configured\n",
			   __func__, __LINE__);
		return;
	}

	PR_DISP_INFO("%s: enable = %d\n", __func__, enable);

	if (enable) {
		if (pdata->panel_info.first_power_on == 1) {
			PR_DISP_INFO("reset already on in first time\n");
			return;
		}

		for (i = 0; i < pdata->panel_info.rst_seq_len; ++i) {
			gpio_set_value((ctrl_pdata->rst_gpio),
				pinfo->rst_seq[i]);
			if (pdata->panel_info.rst_seq[++i])
				usleep_range((pinfo->rst_seq[i] * 1000), (pinfo->rst_seq[i] * 1000) + 500);
		}

		if (pwrdata->lp8556_hwen) {
			gpio_set_value(pwrdata->lp8556_hwen, 1);
			if (pwrdata->lp8556_hwen_post_on_sleep)
				usleep_range((pwrdata->lp8556_hwen_post_on_sleep * 1000), (pwrdata->lp8556_hwen_post_on_sleep * 1000) + 500);
		}
		lp8556_enable(1);
	} else {
		if (!ctrl_pdata->rst_keep_high) {
			gpio_set_value(ctrl_pdata->rst_gpio, 0);
			if (pwrdata->rst_post_off_sleep)
				usleep_range((pwrdata->rst_post_off_sleep * 1000), (pwrdata->rst_post_off_sleep * 1000) + 500);
		}
	}

	PR_DISP_INFO("%s: enable = %d done\n", __func__, enable);
}

static int htc_hay_panel_power_on(struct mdss_panel_data *pdata, int enable)
{
	int ret;

	struct mdss_dsi_ctrl_pdata *ctrl_pdata = NULL;
	struct dsi_power_data *pwrdata = NULL;

	PR_DISP_INFO("%s: en=%d\n", __func__, enable);

	if (pdata == NULL) {
		PR_DISP_ERR("%s: Invalid input data\n", __func__);
		return -EINVAL;
	}

	ctrl_pdata = container_of(pdata, struct mdss_dsi_ctrl_pdata, panel_data);

	if (enable && (mdss_dsi_is_right_ctrl(ctrl_pdata) &&
		mdss_dsi_is_hw_config_split(ctrl_pdata->shared_data))) {
		pr_info("%s not need for dsi right!\n", __func__);
		return 0;
	}
	if (!enable && (mdss_dsi_is_left_ctrl(ctrl_pdata) &&
		mdss_dsi_is_hw_config_split(ctrl_pdata->shared_data))) {
		pr_info("%s not need for dsi left!\n", __func__);
		return 0;
	}

	pwrdata = ctrl_pdata->dsi_pwrctrl_data;

	if (!pwrdata) {
		PR_DISP_ERR("%s: pwrdata not initialized\n", __func__);
		return -EINVAL;
	}

	if (enable) {
		if (pwrdata->vci) {
			
			ret = regulator_set_optimum_mode(pwrdata->vci, 100000);
			if (ret < 0) {
				PR_DISP_ERR("%s: vdda set opt mode failed.\n",
				__func__);
				return ret;
			}
			ret = regulator_enable(pwrdata->vci);
			if (ret) {
				PR_DISP_ERR("%s: Failed to enable regulator.\n",__func__);
				return ret;
			}
		}

		if (pwrdata->avddp5v) {
			
			gpio_set_value(pwrdata->avddp5v, 1);
			if (pwrdata->avddp5v_post_on_sleep)
				usleep_range((pwrdata->avddp5v_post_on_sleep * 1000), (pwrdata->avddp5v_post_on_sleep * 1000) + 500);
		}

		if (pwrdata->aveen5v) {
			
			gpio_set_value(pwrdata->aveen5v, 1);
			if (pwrdata->aveen5v_post_on_sleep)
				usleep_range((pwrdata->aveen5v_post_on_sleep * 1000), (pwrdata->aveen5v_post_on_sleep * 1000) + 500);
		}
	} else {
		send_dsi_status_notify(LCM_EARLY_POWERDOWN);

		if (pwrdata->aveen5v) {
			
			if (pwrdata->aveen5v_pre_off_sleep)
				usleep_range((pwrdata->aveen5v_pre_off_sleep * 1000), (pwrdata->aveen5v_pre_off_sleep * 1000) + 500);
			gpio_set_value(pwrdata->aveen5v, 0);
		}

		if (pwrdata->avddp5v) {
			
			if (pwrdata->avddp5v_pre_off_sleep)
				usleep_range((pwrdata->avddp5v_pre_off_sleep * 1000), (pwrdata->avddp5v_pre_off_sleep * 1000) + 500);
			gpio_set_value(pwrdata->avddp5v, 0);
		}

		if (pwrdata->vci) {
			
			ret = regulator_disable(pwrdata->vci);
			if (ret) {
				PR_DISP_ERR("%s: Failed to disable vdda regulator.\n",
					__func__);
				return ret;
			}
			ret = regulator_set_optimum_mode(pwrdata->vci, 100);
			if (ret < 0) {
				PR_DISP_ERR("%s: vddpll_vreg set opt mode failed.\n",
				__func__);
				return ret;
			}
		}

		send_dsi_status_notify(LCM_POWERDOWN);

		lp8556_enable(0);
		if (pwrdata->lp8556_hwen)
			gpio_set_value(pwrdata->lp8556_hwen, 0);
	}

	PR_DISP_INFO("%s: en=%d done\n", __func__, enable);

	return 0;
}

static struct mdss_dsi_pwrctrl dsi_pwrctrl = {
	.dsi_regulator_init = htc_hay_regulator_init,
	.dsi_regulator_deinit = htc_hay_regulator_deinit,
	.dsi_power_on = htc_hay_panel_power_on,
	.dsi_panel_reset = htc_hay_panel_reset,
};

static struct platform_device dsi_pwrctrl_device = {
	.name          = "mdss_dsi_pwrctrl",
	.id            = -1,
	.dev.platform_data = &dsi_pwrctrl,
};

int __init htc_hay_dsi_panel_power_register(void)
{
	int ret;

	ret = platform_device_register(&dsi_pwrctrl_device);
	if (ret) {
		pr_err("[DISP] %s: dsi_pwrctrl_device register failed! ret =%x\n", __func__, ret);
		return ret;
	}

	ret = nt50358a_init();
	if (ret) {
		pr_err("[DISP] %s: nt50358a_init failed! ret =%x\n", __func__, ret);
		return ret;
	}

	ret = lp8556_init();
	if (ret) {
		pr_err("[DISP] %s: lp8556_init failed! ret =%x\n", __func__, ret);
		return ret;
	}

	return 0;
}
arch_initcall(htc_hay_dsi_panel_power_register);
