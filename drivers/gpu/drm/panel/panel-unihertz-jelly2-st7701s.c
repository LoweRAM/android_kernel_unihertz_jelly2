// SPDX-License-Identifier: GPL-2.0-only
/*
 * Unihertz Jelly 2 ST7701S (Z30043) 480x854 1-lane MIPI DSI panel driver
 *
 * Init/suspend sequences and timings ported from the vendor MT6771 4.14 LCM
 * driver (ST7701S_Z30043).
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

struct jelly2_st7701s {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct regulator_bulk_data supplies[2];
	struct gpio_desc *reset_gpio;
};

static inline struct jelly2_st7701s *to_jelly2_st7701s(struct drm_panel *panel)
{
	return container_of(panel, struct jelly2_st7701s, panel);
}

static void jelly2_st7701s_reset(struct jelly2_st7701s *ctx)
{
	/* Match vendor GPIO45 sequence: high 20ms -> low 50ms -> high 120ms */
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	msleep(20);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	msleep(50);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	msleep(120);
}

static int jelly2_st7701s_on(struct jelly2_st7701s *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	ctx->dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x11);
	mipi_dsi_msleep(&dsi_ctx, 120);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x36, 0x10);

	/* Command2, BK0 */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x77, 0x01, 0x00, 0x00, 0x10);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc0, 0xe9, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc1, 0x0e, 0x0c);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc2, 0x07, 0x06);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc7, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcc, 0x30);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0,
				     0x00, 0x16, 0x1e, 0x0f, 0x13, 0x07, 0x0c, 0x09,
				     0x09, 0x26, 0x04, 0x11, 0x0f, 0x27, 0x2d, 0x13);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb1,
				     0x00, 0x16, 0x1e, 0x0f, 0x13, 0x07, 0x0c, 0x09,
				     0x09, 0x26, 0x04, 0x11, 0x0f, 0x27, 0x2d, 0x13);

	/* Command2, BK1 */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x77, 0x01, 0x00, 0x00, 0x11);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0, 0x7d);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb1, 0x26);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb2, 0x81);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb3, 0x80);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x49);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb7, 0x87);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xba, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbb, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbc, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc1, 0x78);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc2, 0x78);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd0, 0x88);
	mipi_dsi_msleep(&dsi_ctx, 10);

	/* GIP sequence */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe0, 0x00, 0x00, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe1,
				     0x03, 0xa0, 0x05, 0xa0, 0x02, 0xa0, 0x04, 0xa0,
				     0x00, 0x22, 0x22);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe2,
				     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
				     0x00, 0x00, 0x00, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe3, 0x00, 0x00, 0x33, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe4, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe5,
				     0x06, 0x6a, 0xa0, 0xa0, 0x08, 0x6c, 0xa0, 0xa0,
				     0x0a, 0x6e, 0xa0, 0xa0, 0x0c, 0x70, 0xa0, 0xa0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe6, 0x00, 0x00, 0x33, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe7, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe8,
				     0x05, 0x69, 0xa0, 0xa0, 0x07, 0x6b, 0xa0, 0xa0,
				     0x09, 0x6d, 0xa0, 0xa0, 0x0b, 0x6f, 0xa0, 0xa0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xeb,
				     0x00, 0x02, 0xe4, 0xe4, 0x11, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xed,
				     0xab, 0xff, 0x54, 0x76, 0x01, 0xff, 0xff, 0xff,
				     0xff, 0xff, 0xff, 0x10, 0x67, 0x45, 0xff, 0xba);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff,
				     0x10, 0x0d, 0x04, 0x08, 0x3f, 0x1f);

	/* Command2, BK3 */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x77, 0x01, 0x00, 0x00, 0x13);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe5, 0xe4);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xef, 0x08);

	/* Command1 */
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x77, 0x01, 0x00, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x29);
	mipi_dsi_msleep(&dsi_ctx, 20);

	return dsi_ctx.accum_err;
}

static int jelly2_st7701s_off(struct jelly2_st7701s *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	ctx->dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x28);
	mipi_dsi_msleep(&dsi_ctx, 50);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x10);
	mipi_dsi_msleep(&dsi_ctx, 50);

	return dsi_ctx.accum_err;
}

static int jelly2_st7701s_prepare(struct drm_panel *panel)
{
	struct jelly2_st7701s *ctx = to_jelly2_st7701s(panel);
	struct device *dev = &ctx->dsi->dev;
	int ret;

	ret = regulator_enable(ctx->supplies[0].consumer);
	if (ret < 0)
		return ret;
	msleep(10);

	ret = regulator_enable(ctx->supplies[1].consumer);
	if (ret < 0) {
		regulator_disable(ctx->supplies[0].consumer);
		return ret;
	}
	msleep(20);

	jelly2_st7701s_reset(ctx);

	ret = jelly2_st7701s_on(ctx);
	if (ret < 0) {
		dev_err(dev, "Failed to initialize panel: %d\n", ret);
		gpiod_set_value_cansleep(ctx->reset_gpio, 1);
		regulator_disable(ctx->supplies[1].consumer);
		regulator_disable(ctx->supplies[0].consumer);
		return ret;
	}

	return 0;
}

static int jelly2_st7701s_unprepare(struct drm_panel *panel)
{
	struct jelly2_st7701s *ctx = to_jelly2_st7701s(panel);
	struct device *dev = &ctx->dsi->dev;
	int ret;

	ret = jelly2_st7701s_off(ctx);
	if (ret < 0)
		dev_err(dev, "Failed to un-initialize panel: %d\n", ret);

	regulator_disable(ctx->supplies[1].consumer);
	msleep(10);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	msleep(10);
	regulator_disable(ctx->supplies[0].consumer);
	msleep(10);

	return 0;
}

static const struct drm_display_mode jelly2_st7701s_mode = {
	.clock = (480 + 16 + 10 + 16) * (854 + 18 + 2 + 20) * 60 / 1000,
	.hdisplay = 480,
	.hsync_start = 480 + 16,
	.hsync_end = 480 + 16 + 10,
	.htotal = 480 + 16 + 10 + 16,
	.vdisplay = 854,
	.vsync_start = 854 + 18,
	.vsync_end = 854 + 18 + 2,
	.vtotal = 854 + 18 + 2 + 20,
	.width_mm = 37,
	.height_mm = 66,
	.type = DRM_MODE_TYPE_DRIVER,
};

static int jelly2_st7701s_get_modes(struct drm_panel *panel,
				    struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector,
						    &jelly2_st7701s_mode);
}

static const struct drm_panel_funcs jelly2_st7701s_panel_funcs = {
	.prepare = jelly2_st7701s_prepare,
	.unprepare = jelly2_st7701s_unprepare,
	.get_modes = jelly2_st7701s_get_modes,
};

static int jelly2_st7701s_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct jelly2_st7701s *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct jelly2_st7701s, panel,
				   &jelly2_st7701s_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->supplies[0].supply = "vdd1";
	ctx->supplies[1].supply = "vdd2";
	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(ctx->supplies),
				      ctx->supplies);
	if (ret < 0)
		return dev_err_probe(dev, ret, "Failed to get regulators\n");

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "Failed to get reset-gpios\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 1;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST |
			  MIPI_DSI_MODE_LPM | MIPI_DSI_CLOCK_NON_CONTINUOUS;

	ctx->panel.prepare_prev_first = true;

	ret = drm_panel_of_backlight(&ctx->panel);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to get backlight\n");

	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	return 0;
}

static void jelly2_st7701s_remove(struct mipi_dsi_device *dsi)
{
	struct jelly2_st7701s *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id jelly2_st7701s_of_match[] = {
	{ .compatible = "unihertz,jelly2-st7701s" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, jelly2_st7701s_of_match);

static struct mipi_dsi_driver jelly2_st7701s_driver = {
	.probe = jelly2_st7701s_probe,
	.remove = jelly2_st7701s_remove,
	.driver = {
		.name = "panel-unihertz-jelly2-st7701s",
		.of_match_table = jelly2_st7701s_of_match,
	},
};
module_mipi_dsi_driver(jelly2_st7701s_driver);

MODULE_AUTHOR("Alex Lowe");
MODULE_DESCRIPTION("DRM driver for Unihertz Jelly 2 ST7701S Z30043 panel");
MODULE_LICENSE("GPL");
