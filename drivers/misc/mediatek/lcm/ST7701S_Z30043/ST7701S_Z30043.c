#define LOG_TAG "LCM"

#ifndef BUILD_LK
#include <linux/string.h>
#include <linux/kernel.h>
#endif

#include "lcm_drv.h"

#ifdef BUILD_LK
#define LCM_LOGI(string, args...)  dprintf(0, "[LK/"LOG_TAG"]"string, ##args)
#define LCM_LOGD(string, args...)  dprintf(1, "[LK/"LOG_TAG"]"string, ##args)
#else
#define LCM_LOGI(fmt, args...)  pr_debug("[KERNEL/"LOG_TAG"]"fmt, ##args)
#define LCM_LOGD(fmt, args...)  pr_debug("[KERNEL/"LOG_TAG"]"fmt, ##args)
#endif

extern void agold_gpio_set(unsigned int offset, int value);

static struct LCM_UTIL_FUNCS lcm_util;

#define MDELAY(n)       (lcm_util.mdelay(n))

#define dsi_set_cmdq_V22(cmdq, cmd, count, ppara, force_update) \
	lcm_util.dsi_set_cmdq_V22(cmdq, cmd, count, ppara, force_update)

#define FRAME_WIDTH     (480)
#define FRAME_HEIGHT    (854)

#define REGFLAG_DELAY        0xFFE
#define REGFLAG_END_OF_TABLE 0x100

struct LCM_setting_table {
	unsigned int cmd;
	unsigned char count;
	unsigned char para_list[16];
};

static struct LCM_setting_table init_setting[] = {
	{ 0x11, 0, {} },
	{ REGFLAG_DELAY, 120, {} },
	{ 0x36, 1, { 0x10 } },
	{ 0xFF, 5, { 0x77, 0x01, 0x00, 0x00, 0x10 } },
	{ 0xC0, 2, { 0xe9, 0x03 } },
	{ 0xC1, 2, { 0x0e, 0x0c } },
	{ 0xC2, 2, { 0x07, 0x06 } },
	{ 0xC7, 1, { 0x00 } },
	{ 0xCC, 1, { 0x30 } },
	{ 0xB0, 16, { 0x00, 0x16, 0x1e, 0x0f, 0x13, 0x07, 0x0c, 0x09, 0x09, 0x26, 0x04, 0x11, 0x0f, 0x27, 0x2d, 0x13 } },
	{ 0xB1, 16, { 0x00, 0x16, 0x1e, 0x0f, 0x13, 0x07, 0x0c, 0x09, 0x09, 0x26, 0x04, 0x11, 0x0f, 0x27, 0x2d, 0x13 } },
	{ 0xFF, 5, { 0x77, 0x01, 0x00, 0x00, 0x11 } },
	{ 0xB0, 1, { 0x7d } },
	{ 0xB1, 1, { 0x26 } },
	{ 0xB2, 1, { 0x81 } },
	{ 0xB3, 1, { 0x80 } },
	{ 0xB5, 1, { 0x49 } },
	{ 0xB7, 1, { 0x87 } },
	{ 0xB8, 1, { 0x33 } },
	{ 0xBA, 1, { 0x00 } },
	{ 0xBB, 1, { 0x00 } },
	{ 0xBC, 1, { 0x00 } },
	{ 0xC1, 1, { 0x78 } },
	{ 0xC2, 1, { 0x78 } },
	{ 0xD0, 1, { 0x88 } },
	{ REGFLAG_DELAY, 10, {} },
	{ 0xE0, 3, { 0x00, 0x00, 0x02 } },
	{ 0xE1, 11, { 0x03, 0xa0, 0x05, 0xa0, 0x02, 0xa0, 0x04, 0xa0, 0x00, 0x22, 0x22 } },
	{ 0xE2, 13, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ 0xE3, 4, { 0x00, 0x00, 0x33, 0x33 } },
	{ 0xE4, 2, { 0x44, 0x44 } },
	{ 0xE5, 16, { 0x06, 0x6a, 0xa0, 0xa0, 0x08, 0x6c, 0xa0, 0xa0, 0x0a, 0x6e, 0xa0, 0xa0, 0x0c, 0x70, 0xa0, 0xa0 } },
	{ 0xE6, 4, { 0x00, 0x00, 0x33, 0x33 } },
	{ 0xE7, 2, { 0x44, 0x44 } },
	{ 0xE8, 16, { 0x05, 0x69, 0xa0, 0xa0, 0x07, 0x6b, 0xa0, 0xa0, 0x09, 0x6d, 0xa0, 0xa0, 0x0b, 0x6f, 0xa0, 0xa0 } },
	{ 0xEB, 7, { 0x00, 0x02, 0xe4, 0xe4, 0x11, 0x00, 0x00 } },
	{ 0xED, 16, { 0xab, 0xff, 0x54, 0x76, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x10, 0x67, 0x45, 0xff, 0xba } },
	{ 0xFF, 6, { 0x10, 0x0d, 0x04, 0x08, 0x3f, 0x1f } },
	{ 0xFF, 5, { 0x77, 0x01, 0x00, 0x00, 0x13 } },
	{ 0xE5, 1, { 0xe4 } },
	{ 0xEF, 1, { 0x08 } },
	{ 0xFF, 5, { 0x77, 0x01, 0x00, 0x00, 0x00 } },
	{ 0x29, 0, {} },
	{ REGFLAG_DELAY, 20, {} },
	{ REGFLAG_END_OF_TABLE, 0, {} }
};

static struct LCM_setting_table suspend_setting[] = {
	{ 0x28, 0, {} },
	{ REGFLAG_DELAY, 50, {} },
	{ 0x10, 0, {} },
	{ REGFLAG_DELAY, 50, {} },
	{ REGFLAG_END_OF_TABLE, 0, {} }
};

static void push_table(void *cmdq, struct LCM_setting_table *table,
		       unsigned int count, unsigned char force_update)
{
	unsigned int i;
	unsigned int cmd;

	for (i = 0; i < count; i++) {
		cmd = table[i].cmd;
		switch (cmd) {
		case REGFLAG_DELAY:
			MDELAY(table[i].count);
			break;
		case REGFLAG_END_OF_TABLE:
			break;
		default:
			dsi_set_cmdq_V22(cmdq, cmd, table[i].count,
					 table[i].para_list, force_update);
		}
	}
}

static void lcm_set_util_funcs(const struct LCM_UTIL_FUNCS *util)
{
	memcpy(&lcm_util, util, sizeof(struct LCM_UTIL_FUNCS));
}

static void lcm_get_params(struct LCM_PARAMS *params)
{
	memset(params, 0, sizeof(struct LCM_PARAMS));
	params->type = LCM_TYPE_DSI;

	params->width = FRAME_WIDTH;
	params->height = FRAME_HEIGHT;
	params->physical_width = 37;
	params->physical_height = 66;

	params->dbi.io_driving_current = LCM_DRIVING_CURRENT_4MA;

	params->dsi.mode = BURST_VDO_MODE;
	params->dsi.LANE_NUM = LCM_ONE_LANE;

	params->dsi.data_format.color_order = LCM_COLOR_ORDER_RGB;
	params->dsi.data_format.trans_seq = LCM_DSI_TRANS_SEQ_MSB_FIRST;
	params->dsi.data_format.padding = LCM_DSI_PADDING_ON_LSB;
	params->dsi.data_format.format = LCM_DSI_FORMAT_RGB888;

	params->dsi.packet_size = 256;
	params->dsi.intermediat_buffer_num = 0;
	params->dsi.PS = LCM_PACKED_PS_24BIT_RGB888;

	params->dsi.vertical_sync_active = 2;
	params->dsi.vertical_backporch = 20;
	params->dsi.vertical_frontporch = 18;
	params->dsi.vertical_active_line = FRAME_HEIGHT;

	params->dsi.horizontal_sync_active = 10;
	params->dsi.horizontal_backporch = 16;
	params->dsi.horizontal_frontporch = 16;
	params->dsi.horizontal_active_pixel = FRAME_WIDTH;

	params->dsi.PLL_CLOCK = 348;
	params->dsi.ssc_disable = 0;
}

static void lcm_init(void)
{
	LCM_LOGD("%s enter\n", __func__);
	agold_gpio_set(177, 1);
	MDELAY(10);
	agold_gpio_set(175, 1);
	MDELAY(20);
	agold_gpio_set(45, 1);
	MDELAY(20);
	agold_gpio_set(45, 0);
	MDELAY(50);
	agold_gpio_set(45, 1);
	MDELAY(120);

	push_table(0, init_setting,
		   sizeof(init_setting) / sizeof(struct LCM_setting_table), 1);
}

static void lcm_suspend(void)
{
	LCM_LOGD("%s enter\n", __func__);
	push_table(0, suspend_setting,
		   sizeof(suspend_setting) / sizeof(struct LCM_setting_table), 1);
	agold_gpio_set(175, 0);
	MDELAY(10);
	agold_gpio_set(45, 0);
	MDELAY(10);
	agold_gpio_set(177, 0);
	MDELAY(10);
}

static void lcm_resume(void)
{
	LCM_LOGD("%s enter\n", __func__);
	lcm_init();
}

static unsigned int lcm_compare_id(void)
{
	return 1;
}

struct LCM_DRIVER ST7701S_Z30043_lcm_drv = {
	.name = "ST7701S_Z30043",
	.set_util_funcs = lcm_set_util_funcs,
	.get_params = lcm_get_params,
	.init = lcm_init,
	.compare_id = lcm_compare_id,
	.resume = lcm_resume,
	.suspend = lcm_suspend,
};
