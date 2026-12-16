#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/skbuff.h>
#include <linux/wlan_plat.h>
#include <linux/gpio.h>

#include <plat/devs.h>
#include <plat/sdhci.h>
#include <plat/gpio-cfg.h>
#include <mach/regs-gpio.h>
#include <mach/gpio.h>

#include "board-universal3250.h"

#define GPIO_LEVEL_LOW		0
#define GPIO_LEVEL_HIGH		1
#define GPIO_LEVEL_NONE		2

#define GPIO_WLAN_SDIO_CLK	EXYNOS3_GPK1(0)
#define GPIO_WLAN_SDIO_CLK_AF	2
#define GPIO_WLAN_SDIO_CMD	EXYNOS3_GPK1(1)
#define GPIO_WLAN_SDIO_CMD_AF	2
#define GPIO_WLAN_SDIO_D0	EXYNOS3_GPK1(3)
#define GPIO_WLAN_SDIO_D0_AF	2
#define GPIO_WLAN_SDIO_D1	EXYNOS3_GPK1(4)
#define GPIO_WLAN_SDIO_D1_AF	2
#define GPIO_WLAN_SDIO_D2	EXYNOS3_GPK1(5)
#define GPIO_WLAN_SDIO_D2_AF	2
#define GPIO_WLAN_SDIO_D3	EXYNOS3_GPK1(6)
#define GPIO_WLAN_SDIO_D3_AF	2

#define GPIO_WLAN_EN		EXYNOS3_GPE0(4)
#define GPIO_WLAN_EN_AF		1
#define GPIO_WLAN_HOST_WAKE	EXYNOS3_GPX1(1)
#define GPIO_WLAN_HOST_WAKE_AF	0xF

static unsigned int wlan_on_gpio_table[][4] = {
	{GPIO_WLAN_EN, GPIO_WLAN_EN_AF, GPIO_LEVEL_HIGH, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_HOST_WAKE, GPIO_WLAN_HOST_WAKE_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_DOWN},
};

static unsigned int wlan_off_gpio_table[][4] = {
	{GPIO_WLAN_EN, GPIO_WLAN_EN_AF, GPIO_LEVEL_LOW, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_HOST_WAKE, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_DOWN},
};

static unsigned int wlan_sdio_on_table[][4] = {
	{GPIO_WLAN_SDIO_CLK, GPIO_WLAN_SDIO_CLK_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_CMD, GPIO_WLAN_SDIO_CMD_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_UP},
	{GPIO_WLAN_SDIO_D0, GPIO_WLAN_SDIO_D0_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_UP},
	{GPIO_WLAN_SDIO_D1, GPIO_WLAN_SDIO_D1_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_UP},
	{GPIO_WLAN_SDIO_D2, GPIO_WLAN_SDIO_D2_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_UP},
	{GPIO_WLAN_SDIO_D3, GPIO_WLAN_SDIO_D3_AF,
	 GPIO_LEVEL_NONE, S3C_GPIO_PULL_UP},
};

static unsigned int wlan_sdio_off_table[][4] = {
	{GPIO_WLAN_SDIO_CLK, 1, GPIO_LEVEL_LOW, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_CMD, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_D0, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_D1, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_D2, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
	{GPIO_WLAN_SDIO_D3, 0, GPIO_LEVEL_NONE, S3C_GPIO_PULL_NONE},
};

static void s3c_config_gpio_alive_table(int array_size, unsigned int (*gpio_table)[4])
{
	u32 i, gpio;

	for (i = 0; i < array_size; i++) {
		gpio = gpio_table[i][0];
		s3c_gpio_cfgpin(gpio, S3C_GPIO_SFN(gpio_table[i][1]));
		s3c_gpio_setpull(gpio, gpio_table[i][3]);
		if (gpio_table[i][2] != GPIO_LEVEL_NONE)
			gpio_set_value(gpio, gpio_table[i][2]);
	}
}

static int brcm_wlan_power(int onoff)
{
	pr_info("%s: power %s\n", __func__, onoff ? "on" : "off");

	if (onoff) {
		s3c_config_gpio_alive_table(ARRAY_SIZE(wlan_on_gpio_table),
					    wlan_on_gpio_table);
		s5p_gpio_set_pd_cfg(GPIO_WLAN_EN, S5P_GPIO_PD_PREV_STATE);
		udelay(200);
		gpio_set_value(GPIO_WLAN_EN, GPIO_LEVEL_HIGH);
		msleep(100);
		pr_debug("WLAN: GPIO_WLAN_EN = %d\n",
			 gpio_get_value(GPIO_WLAN_EN));
	} else {
		gpio_set_value(GPIO_WLAN_EN, GPIO_LEVEL_LOW);
		s3c_config_gpio_alive_table(ARRAY_SIZE(wlan_off_gpio_table),
					    wlan_off_gpio_table);
		s5p_gpio_set_pd_cfg(GPIO_WLAN_EN, S5P_GPIO_PD_OUTPUT0);
		pr_debug("WLAN: GPIO_WLAN_EN = %d\n",
			 gpio_get_value(GPIO_WLAN_EN));
	}

	return 0;
}

static int brcm_wlan_reset(int onoff)
{
	gpio_set_value(GPIO_WLAN_EN,
		       onoff ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);
	return 0;
}

static int brcm_wlan_set_carddetect(int onoff)
{
	if (onoff) {
		s3c_config_gpio_alive_table(ARRAY_SIZE(wlan_sdio_on_table),
					    wlan_sdio_on_table);
	} else {
		s3c_config_gpio_alive_table(ARRAY_SIZE(wlan_sdio_off_table),
					    wlan_sdio_off_table);
	}

	mdelay(10);
	mmc_force_presence_change(&exynos4_device_dwmci1, onoff);
	msleep(500);

	return 0;
}

#define WLC_CNTRY_BUF_SZ 4
struct cntry_locales_custom {
	char iso_abbrev[WLC_CNTRY_BUF_SZ];
	char custom_locale[WLC_CNTRY_BUF_SZ];
	int  custom_locale_rev;
};

static struct cntry_locales_custom brcm_wlan_translate_custom_table[] = {
	{"",   "XZ", 11},
	{"US", "US", 69},
	{"CA", "US", 69},
	{"EU", "EU", 5},
	{"RU", "RU", 0},
	{"GB", "EU", 5},
	{"DE", "EU", 5},
	{"FR", "EU", 5},
	{"KR", "XY", 3},
	{"CN", "XY", 3},
};

static void *brcm_wlan_get_country_code(char *ccode)
{
	int size = ARRAY_SIZE(brcm_wlan_translate_custom_table);
	int i;

	if (!ccode)
		return NULL;

	for (i = 0; i < size; i++)
		if (strcmp(ccode,
			   brcm_wlan_translate_custom_table[i].iso_abbrev) == 0)
			return &brcm_wlan_translate_custom_table[i];

	return &brcm_wlan_translate_custom_table[0];
}

static struct resource brcm_wlan_resources[] = {
	[0] = {
		.name	= "bcmdhd_wlan_irq",
		.start	= IRQ_EINT(9),
		.end	= IRQ_EINT(9),
		.flags	= IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL |
			  IORESOURCE_IRQ_SHAREABLE,
	},
};

static struct wifi_platform_data brcm_wlan_control = {
	.set_power		= brcm_wlan_power,
	.set_reset		= brcm_wlan_reset,
	.set_carddetect		= brcm_wlan_set_carddetect,
	.get_country_code	= brcm_wlan_get_country_code,
};

static struct platform_device brcm_device_wlan = {
	.name		= "bcmdhd_wlan",
	.id		= 1,
	.num_resources	= ARRAY_SIZE(brcm_wlan_resources),
	.resource	= brcm_wlan_resources,
	.dev		= {
		.platform_data = &brcm_wlan_control,
	},
};

int __init brcm_wlan_init(void)
{
	int ret;

	pr_info("%s: start\n", __func__);

	ret = gpio_request_one(GPIO_WLAN_EN, GPIOF_OUT_INIT_LOW, "WLAN_EN");
	if (ret)
		pr_err("%s: gpio_request WLAN_EN failed (%d)\n", __func__, ret);

	ret = gpio_request_one(GPIO_WLAN_HOST_WAKE, GPIOF_IN, "WLAN_HOST_WAKE");
	if (ret)
		pr_err("%s: gpio_request WLAN_HOST_WAKE failed (%d)\n",
		       __func__, ret);

	brcm_wlan_resources[0].start = gpio_to_irq(GPIO_WLAN_HOST_WAKE);
	brcm_wlan_resources[0].end = brcm_wlan_resources[0].start;

	return platform_device_register(&brcm_device_wlan);
}
