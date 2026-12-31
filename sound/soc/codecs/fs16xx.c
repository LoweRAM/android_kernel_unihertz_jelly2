// SPDX-License-Identifier: GPL-2.0-only
//
// ASoC codec driver for FourSemi FS16xx/FS1860 SmartPA amplifiers
// (e.g., Unihertz Jelly 2 speaker_amp@34 on i2c6, DEVID=0x0703).

#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/tlv.h>

#define FS16XX_REG_STATUS		0x00
#define FS16XX_REG_DEVID		0x03
#define FS16XX_REG_I2SCTRL		0x04
#define FS16XX_REG_AUDIOCTRL		0x06
#define FS16XX_REG_SYSCTRL		0x09
#define FS16XX_REG_MAX			0xff

#define FS16XX_I2SCTRL_SR_MASK		GENMASK(15, 12)
#define FS16XX_I2SCTRL_SR_SHIFT		12

#define FS16XX_AUDIOCTRL_VOL_MASK	GENMASK(15, 8)
#define FS16XX_AUDIOCTRL_VOL_SHIFT	8

#define FS16XX_SYSCTRL_PWDN		BIT(0)
#define FS16XX_SYSCTRL_AMPE		BIT(3)

struct fs16xx_priv {
	struct device *dev;
	struct regmap *regmap;
	unsigned int devid;
	bool enabled;
};

static const struct regmap_config fs16xx_regmap_config = {
	.reg_bits = 8,
	.val_bits = 16,
	.max_register = FS16XX_REG_MAX,
	.val_format_endian = REGMAP_ENDIAN_BIG,
};

static const DECLARE_TLV_DB_SCALE(fs16xx_vol_tlv, -9000, 35, 0);

static const struct snd_kcontrol_new fs16xx_controls[] = {
	SOC_SINGLE_TLV("Speaker Playback Volume", FS16XX_REG_AUDIOCTRL,
		       FS16XX_AUDIOCTRL_VOL_SHIFT, 0xff, 0, fs16xx_vol_tlv),
};

static int fs16xx_hw_params(struct snd_pcm_substream *substream,
			    struct snd_pcm_hw_params *params,
			    struct snd_soc_dai *dai)
{
	struct fs16xx_priv *priv = snd_soc_component_get_drvdata(dai->component);
	unsigned int sr;

	switch (params_rate(params)) {
	case 8000:
		sr = 0x0;
		break;
	case 16000:
		sr = 0x3;
		break;
	case 32000:
		sr = 0x6;
		break;
	case 44100:
		sr = 0x7;
		break;
	case 48000:
		sr = 0x8;
		break;
	default:
		dev_err(priv->dev, "unsupported sample rate %u\n",
			params_rate(params));
		return -EINVAL;
	}

	return regmap_update_bits(priv->regmap, FS16XX_REG_I2SCTRL,
				  FS16XX_I2SCTRL_SR_MASK,
				  sr << FS16XX_I2SCTRL_SR_SHIFT);
}

static int fs16xx_mute_stream(struct snd_soc_dai *dai, int mute, int stream)
{
	struct fs16xx_priv *priv = snd_soc_component_get_drvdata(dai->component);
	unsigned int status = 0;
	int ret;

	if (stream != SNDRV_PCM_STREAM_PLAYBACK)
		return 0;

	if (mute) {
		ret = regmap_update_bits(priv->regmap, FS16XX_REG_SYSCTRL,
					 FS16XX_SYSCTRL_AMPE | FS16XX_SYSCTRL_PWDN,
					 FS16XX_SYSCTRL_PWDN);
		priv->enabled = false;
	} else {
		ret = regmap_update_bits(priv->regmap, FS16XX_REG_SYSCTRL,
					 FS16XX_SYSCTRL_AMPE | FS16XX_SYSCTRL_PWDN,
					 FS16XX_SYSCTRL_AMPE);
		if (!ret) {
			usleep_range(5000, 10000);
			if (regmap_read(priv->regmap, FS16XX_REG_STATUS, &status) == 0)
				dev_dbg(priv->dev, "amp enabled (STATUS=0x%04x)\n",
					status);
			priv->enabled = true;
		}
	}

	return ret;
}

static const struct snd_soc_dai_ops fs16xx_dai_ops = {
	.hw_params = fs16xx_hw_params,
	.mute_stream = fs16xx_mute_stream,
};

static struct snd_soc_dai_driver fs16xx_dai = {
	.name = "fs16xx-aif",
	.playback = {
		.stream_name = "Playback",
		.channels_min = 1,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000 | SNDRV_PCM_RATE_16000 |
			 SNDRV_PCM_RATE_32000 | SNDRV_PCM_RATE_44100 |
			 SNDRV_PCM_RATE_48000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE |
			   SNDRV_PCM_FMTBIT_S24_LE |
			   SNDRV_PCM_FMTBIT_S32_LE,
	},
	.capture = {
		.stream_name = "Capture",
		.channels_min = 1,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000 | SNDRV_PCM_RATE_16000 |
			 SNDRV_PCM_RATE_32000 | SNDRV_PCM_RATE_44100 |
			 SNDRV_PCM_RATE_48000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE |
			   SNDRV_PCM_FMTBIT_S24_LE |
			   SNDRV_PCM_FMTBIT_S32_LE,
	},
	.ops = &fs16xx_dai_ops,
};

static const struct snd_soc_component_driver fs16xx_component_driver = {
	.name = "fs16xx",
	.controls = fs16xx_controls,
	.num_controls = ARRAY_SIZE(fs16xx_controls),
};

static int fs16xx_i2c_probe(struct i2c_client *i2c)
{
	struct fs16xx_priv *priv;
	int ret;

	priv = devm_kzalloc(&i2c->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = &i2c->dev;
	i2c_set_clientdata(i2c, priv);

	priv->regmap = devm_regmap_init_i2c(i2c, &fs16xx_regmap_config);
	if (IS_ERR(priv->regmap))
		return dev_err_probe(&i2c->dev, PTR_ERR(priv->regmap),
				     "failed to init regmap\n");

	ret = regmap_read(priv->regmap, FS16XX_REG_DEVID, &priv->devid);
	if (ret)
		return dev_err_probe(&i2c->dev, ret,
				     "failed to read DEVID (0x%02x)\n",
				     FS16XX_REG_DEVID);

	/* Ensure the amplifier starts powered down cleanly. */
	regmap_update_bits(priv->regmap, FS16XX_REG_SYSCTRL,
			   FS16XX_SYSCTRL_AMPE | FS16XX_SYSCTRL_PWDN,
			   FS16XX_SYSCTRL_PWDN);

	dev_info(&i2c->dev, "FourSemi SmartPA detected: DEVID=0x%04x at 0x%02x\n",
		 priv->devid, i2c->addr);

	return devm_snd_soc_register_component(&i2c->dev,
					       &fs16xx_component_driver,
					       &fs16xx_dai, 1);
}

static const struct of_device_id fs16xx_of_match[] = {
	{ .compatible = "foursemi,fs16xx" },
	{ .compatible = "foursemi,fs1860" },
	{}
};
MODULE_DEVICE_TABLE(of, fs16xx_of_match);

static const struct i2c_device_id fs16xx_i2c_id[] = {
	{ "fs16xx", 0 },
	{ "fs1860", 0 },
	{}
};
MODULE_DEVICE_TABLE(i2c, fs16xx_i2c_id);

static struct i2c_driver fs16xx_i2c_driver = {
	.driver = {
		.name = "fs16xx",
		.of_match_table = fs16xx_of_match,
	},
	.probe = fs16xx_i2c_probe,
	.id_table = fs16xx_i2c_id,
};
module_i2c_driver(fs16xx_i2c_driver);

MODULE_DESCRIPTION("ASoC driver for FourSemi FS16xx/FS1860 SmartPA");
MODULE_LICENSE("GPL");
