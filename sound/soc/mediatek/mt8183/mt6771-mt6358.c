// SPDX-License-Identifier: GPL-2.0
//
// Minimal ASoC machine driver for MT6771/MT8183 boards with MT6358 PMIC codec
// (e.g., Unihertz Jelly 2).

#include <linux/mfd/mt6397/core.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/workqueue.h>
#include <sound/control.h>
#include <sound/jack.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>

#include "mt8183-afe-common.h"

/* MT6358 PMIC ACCDET EINT0 registers & bits (3.5mm jack detection) */
#define MT6358_AUD_TOP_CKPDN_CON0	0x220c
#define MT6358_AUD_TOP_RST_CON0		0x2220
#define MT6358_RG_ACCDET_CK_PDN_B0	BIT(0)
#define MT6358_RG_ACCDET_RST_B1		BIT(1)

#define MT6358_AUDENC_ANA_CON6		0x2394
#define MT6358_AUDENC_ANA_CON10		0x239c
#define MT6358_AUDENC_ANA_CON11		0x239e
#define MT6358_RG_AUDSPARE_FSTDSCHRG	(BIT(5) | BIT(6))
#define MT6358_RG_AUD_MICBIAS1_LOWP_EN	BIT(2)
#define MT6358_ACCDET_MIC_VOL_6		(6 << 4)
#define MT6358_ACCDET_MODE_ANA11_MODE1	0x0807

#define MT6358_ACCDET_CTRL		0x250a
#define MT6358_ACCDET_EINT0_EN_B2	BIT(2)

#define MT6358_ACCDET_STATE_SWCTRL	0x250c
#define MT6358_ACCDET_EINT0_PWM_EN_B3	BIT(3)
#define MT6358_ACCDET_EINT0_PWM_IDLE_B11 BIT(11)

#define MT6358_ACCDET_EINT0_CTL		0x2526
#define MT6358_ACCDET_EINT0_DEB_CLR	GENMASK(6, 3)
#define MT6358_ACCDET_EINT0_DEB_IN_256	(0x0e << 3)
#define MT6358_ACCDET_EINT0_PWM_THRSH_MASK GENMASK(10, 8)
#define MT6358_ACCDET_EINT0_PWM_THRSH	(0x06 << 8)
#define MT6358_ACCDET_EINT0_PWM_WIDTH_MASK GENMASK(13, 12)
#define MT6358_ACCDET_EINT0_PWM_WIDTH	(0x02 << 12)

#define MT6358_ACCDET_EINT0_STATE	0x252c
#define MT6358_ACCDET_EINT0_PIN_HIGH	BIT(14)

struct mt6771_mt6358_priv {
	struct snd_soc_jack hp_jack;
	struct regmap *pmic_regmap;
	struct delayed_work jack_work;
	bool jack_plugged;
	bool jack_ready;
	bool jack_enabled;
};

static struct mt6771_mt6358_priv mt6771_priv;

/* FE */
SND_SOC_DAILINK_DEFS(playback1,
	DAILINK_COMP_ARRAY(COMP_CPU("DL1")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(playback2,
	DAILINK_COMP_ARRAY(COMP_CPU("DL2")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(playback3,
	DAILINK_COMP_ARRAY(COMP_CPU("DL3")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(capture1,
	DAILINK_COMP_ARRAY(COMP_CPU("UL1")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(capture2,
	DAILINK_COMP_ARRAY(COMP_CPU("UL2")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(capture3,
	DAILINK_COMP_ARRAY(COMP_CPU("UL3")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

/* BE */
SND_SOC_DAILINK_DEFS(primary_codec,
	DAILINK_COMP_ARRAY(COMP_CPU("ADDA")),
	DAILINK_COMP_ARRAY(COMP_CODEC("mt6358-sound", "mt6358-snd-codec-aif1")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(i2s3_amp,
	DAILINK_COMP_ARRAY(COMP_CPU("I2S3")),
	DAILINK_COMP_ARRAY(COMP_CODEC("fs16xx.6-0034", "fs16xx-aif")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

static int mt6771_i2s_hw_params(struct snd_pcm_substream *substream,
				struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = snd_soc_substream_to_rtd(substream);
	unsigned int rate = params_rate(params);
	unsigned int mclk_fs = rate * 128;

	return snd_soc_dai_set_sysclk(snd_soc_rtd_to_cpu(rtd, 0),
				      0, mclk_fs, SND_SOC_CLOCK_OUT);
}

static const struct snd_soc_ops mt6771_i2s_ops = {
	.hw_params = mt6771_i2s_hw_params,
};

static struct snd_soc_dai_link mt6771_mt6358_dai_links[] = {
	/* FE (capital 'L' in "PLayback" matches MediaTek's audio.primary.mt6771.so lookup) */
	{
		.name = "MultiMedia1_PLayback",
		.stream_name = "MultiMedia1_PLayback",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.playback_only = 1,
		SND_SOC_DAILINK_REG(playback1),
	},
	{
		.name = "I2S0DL1_PLayback",
		.stream_name = "I2S0DL1_PLayback",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.playback_only = 1,
		SND_SOC_DAILINK_REG(playback2),
	},
	{
		.name = "Deep_Buffer_PLayback",
		.stream_name = "Deep_Buffer_PLayback",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.playback_only = 1,
		SND_SOC_DAILINK_REG(playback3),
	},
	{
		.name = "MultiMedia1_Capture",
		.stream_name = "MultiMedia1_Capture",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.capture_only = 1,
		SND_SOC_DAILINK_REG(capture1),
	},
	{
		.name = "MultiMediaData2_Capture",
		.stream_name = "MultiMediaData2_Capture",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.capture_only = 1,
		SND_SOC_DAILINK_REG(capture2),
	},
	{
		.name = "Capture_3",
		.stream_name = "Capture_3",
		.trigger = { SND_SOC_DPCM_TRIGGER_PRE,
			     SND_SOC_DPCM_TRIGGER_PRE },
		.dynamic = 1,
		.capture_only = 1,
		SND_SOC_DAILINK_REG(capture3),
	},
	/* BE */
	{
		.name = "Primary Codec",
		.no_pcm = 1,
		.ignore_suspend = 1,
		SND_SOC_DAILINK_REG(primary_codec),
	},
	{
		.name = "I2S3 Speaker Amp",
		.no_pcm = 1,
		.ignore_suspend = 1,
		.ops = &mt6771_i2s_ops,
		SND_SOC_DAILINK_REG(i2s3_amp),
	},
};

static int mt6771_set_mixer_val(struct snd_soc_card *card, const char *name,
				long val)
{
	struct snd_kcontrol *kctl;
	struct snd_ctl_elem_value ucontrol;
	int ret;

	down_read(&card->snd_card->controls_rwsem);
	kctl = snd_soc_card_get_kcontrol(card, name);
	if (!kctl || !kctl->put) {
		up_read(&card->snd_card->controls_rwsem);
		dev_warn(card->dev, "mixer control '%s' not found\n", name);
		return -ENOENT;
	}

	memset(&ucontrol, 0, sizeof(ucontrol));
	ucontrol.value.integer.value[0] = val;
	ret = kctl->put(kctl, &ucontrol);
	up_read(&card->snd_card->controls_rwsem);
	if (ret < 0)
		dev_warn(card->dev, "mixer '%s' put(%ld) failed: %d\n",
			 name, val, ret);
	else
		dev_dbg(card->dev, "mixer '%s' put(%ld) -> %d\n",
			name, val, ret);
	return ret;
}

static int mt6771_set_mixer_enum(struct snd_soc_card *card, const char *name,
				 unsigned int idx)
{
	struct snd_kcontrol *kctl;
	struct snd_ctl_elem_value ucontrol;
	int ret;

	down_read(&card->snd_card->controls_rwsem);
	kctl = snd_soc_card_get_kcontrol(card, name);
	if (!kctl || !kctl->put) {
		up_read(&card->snd_card->controls_rwsem);
		dev_warn(card->dev, "enum control '%s' not found\n", name);
		return -ENOENT;
	}

	memset(&ucontrol, 0, sizeof(ucontrol));
	ucontrol.value.enumerated.item[0] = idx;
	ret = kctl->put(kctl, &ucontrol);
	up_read(&card->snd_card->controls_rwsem);
	if (ret < 0)
		dev_warn(card->dev, "enum '%s' put(%u) failed: %d\n",
			 name, idx, ret);
	else
		dev_dbg(card->dev, "enum '%s' put(%u) -> %d\n",
			name, idx, ret);
	return ret;
}

static struct snd_soc_card mt6771_mt6358_card;

static void mt6771_jack_poll_work_fn(struct work_struct *work)
{
	struct regmap *regmap = mt6771_priv.pmic_regmap;
	unsigned int state = 0;
	bool plugged;

	if (!regmap || !READ_ONCE(mt6771_priv.jack_ready))
		return;

	if (regmap_read(regmap, MT6358_ACCDET_EINT0_STATE, &state) == 0) {
		/* LEVEL_LOW EINT0: BIT(14) == 0 means inserted (0x8000), 1 means removed (0xc000). */
		plugged = !(state & MT6358_ACCDET_EINT0_PIN_HIGH);
		if (plugged != mt6771_priv.jack_plugged) {
			mt6771_priv.jack_plugged = plugged;
			snd_soc_jack_report(&mt6771_priv.hp_jack,
					    plugged ? SND_JACK_HEADPHONE : 0,
					    SND_JACK_HEADPHONE);
			dev_info(mt6771_mt6358_card.dev,
				 "headphone jack %s (state=0x%x)\n",
				 plugged ? "inserted" : "removed", state);
		}
	}

	if (READ_ONCE(mt6771_priv.jack_ready))
		schedule_delayed_work(&mt6771_priv.jack_work,
				      msecs_to_jiffies(250));
}

static void mt6771_mt6358_teardown_jack(void)
{
	WRITE_ONCE(mt6771_priv.jack_ready, false);
	cancel_delayed_work_sync(&mt6771_priv.jack_work);
	if (mt6771_priv.pmic_regmap)
		regmap_update_bits(mt6771_priv.pmic_regmap,
				   MT6358_ACCDET_CTRL,
				   MT6358_ACCDET_EINT0_EN_B2, 0);
}

static void mt6771_mt6358_init_jack(struct snd_soc_card *card)
{
	struct snd_soc_pcm_runtime *rtd;
	struct snd_soc_dai *codec_dai;
	struct mt6397_chip *mt6397;
	struct regmap *regmap = NULL;
	unsigned int state = 0;
	int ret;

	if (!mt6771_priv.jack_enabled)
		return;

	for_each_card_rtds(card, rtd) {
		if (!strcmp(rtd->dai_link->name, "Primary Codec")) {
			codec_dai = snd_soc_rtd_to_codec(rtd, 0);
			if (codec_dai && codec_dai->component &&
			    codec_dai->component->dev &&
			    codec_dai->component->dev->parent) {
				mt6397 = dev_get_drvdata(
					codec_dai->component->dev->parent);
				if (mt6397)
					regmap = mt6397->regmap;
			}
			break;
		}
	}
	if (!regmap) {
		dev_warn(card->dev, "MT6358 PMIC regmap not found; jack disabled\n");
		return;
	}
	mt6771_priv.pmic_regmap = regmap;

	ret = snd_soc_card_jack_new(card, "Headphones", SND_JACK_HEADPHONE,
				    &mt6771_priv.hp_jack);
	if (ret) {
		dev_warn(card->dev, "failed to create headphone jack: %d\n", ret);
		return;
	}

	/* Power on ACCDET clock and pulse reset (matches kernel_4_14 accdet_init_once) */
	regmap_update_bits(regmap, MT6358_AUD_TOP_CKPDN_CON0,
			   MT6358_RG_ACCDET_CK_PDN_B0, 0);
	regmap_update_bits(regmap, MT6358_AUD_TOP_RST_CON0,
			   MT6358_RG_ACCDET_RST_B1, MT6358_RG_ACCDET_RST_B1);
	regmap_update_bits(regmap, MT6358_AUD_TOP_RST_CON0,
			   MT6358_RG_ACCDET_RST_B1, 0);

	/* Analog micbias vol=6, ACC mode=1, and fast discharge for LEVEL_LOW */
	regmap_update_bits(regmap, MT6358_AUDENC_ANA_CON10,
			   MT6358_ACCDET_MIC_VOL_6 | MT6358_RG_AUD_MICBIAS1_LOWP_EN,
			   MT6358_ACCDET_MIC_VOL_6 | MT6358_RG_AUD_MICBIAS1_LOWP_EN);
	regmap_update_bits(regmap, MT6358_AUDENC_ANA_CON11,
			   MT6358_ACCDET_MODE_ANA11_MODE1,
			   MT6358_ACCDET_MODE_ANA11_MODE1);
	regmap_update_bits(regmap, MT6358_AUDENC_ANA_CON6,
			   MT6358_RG_AUDSPARE_FSTDSCHRG,
			   MT6358_RG_AUDSPARE_FSTDSCHRG);

	/* Configure EINT0 PWM width/threshold and debounce */
	regmap_update_bits(regmap, MT6358_ACCDET_EINT0_CTL,
			   MT6358_ACCDET_EINT0_PWM_THRSH_MASK |
			   MT6358_ACCDET_EINT0_PWM_WIDTH_MASK |
			   MT6358_ACCDET_EINT0_DEB_CLR,
			   MT6358_ACCDET_EINT0_PWM_THRSH |
			   MT6358_ACCDET_EINT0_PWM_WIDTH |
			   MT6358_ACCDET_EINT0_DEB_IN_256);

	/* Enable EINT0 PWM and idle high */
	regmap_update_bits(regmap, MT6358_ACCDET_STATE_SWCTRL,
			   MT6358_ACCDET_EINT0_PWM_EN_B3 |
			   MT6358_ACCDET_EINT0_PWM_IDLE_B11,
			   MT6358_ACCDET_EINT0_PWM_EN_B3 |
			   MT6358_ACCDET_EINT0_PWM_IDLE_B11);

	/* Enable ACCDET EINT0 hardware comparator */
	regmap_update_bits(regmap, MT6358_ACCDET_CTRL,
			   MT6358_ACCDET_EINT0_EN_B2,
			   MT6358_ACCDET_EINT0_EN_B2);

	/* Report initial state and poll EINT0_STATE BIT(14) cleanly */
	ret = regmap_read(regmap, MT6358_ACCDET_EINT0_STATE, &state);
	if (ret) {
		dev_warn(card->dev, "failed to read ACCDET EINT0 state: %d\n", ret);
		mt6771_priv.jack_plugged = false;
	} else {
		mt6771_priv.jack_plugged = !(state & MT6358_ACCDET_EINT0_PIN_HIGH);
	}
	WRITE_ONCE(mt6771_priv.jack_ready, true);
	snd_soc_jack_report(&mt6771_priv.hp_jack,
			    mt6771_priv.jack_plugged ? SND_JACK_HEADPHONE : 0,
			    SND_JACK_HEADPHONE);
	dev_info(card->dev, "MT6358 ACCDET EINT0 jack detection enabled (initial=%s state=0x%x)\n",
		 mt6771_priv.jack_plugged ? "inserted" : "removed", state);

	schedule_delayed_work(&mt6771_priv.jack_work, msecs_to_jiffies(250));
}

static void mt6771_mt6358_apply_defaults(struct snd_soc_card *card)
{
	static const char * const switches[] = {
		"ADDA_DL_CH1 DL1_CH1",
		"ADDA_DL_CH2 DL1_CH2",
		"ADDA_DL_CH1 DL2_CH1",
		"ADDA_DL_CH2 DL2_CH2",
		"ADDA_DL_CH1 DL3_CH1",
		"ADDA_DL_CH2 DL3_CH2",
		"UL1_CH1 ADDA_UL_CH1",
		"UL1_CH2 ADDA_UL_CH2",
		"UL2_CH1 ADDA_UL_CH1",
		"UL2_CH2 ADDA_UL_CH2",
		"UL3_CH1 ADDA_UL_CH1",
		"UL3_CH2 ADDA_UL_CH2",
		"I2S3_CH1 DL1_CH1",
		"I2S3_CH2 DL1_CH2",
		"I2S3_CH1 DL2_CH1",
		"I2S3_CH2 DL2_CH2",
		"I2S3_CH1 DL3_CH1",
		"I2S3_CH2 DL3_CH2",
	};
	int i;

	if (!card->snd_card || !card->dapm)
		return;

	for (i = 0; i < ARRAY_SIZE(switches); i++)
		mt6771_set_mixer_val(card, switches[i], 1);

	/* Route playback to MT6358 DAC Normal Path -> HP ("Audio Playback").
	 * Keep LOL Mux open so LINEOUT L doesn't load DACL (left channel).
	 */
	mt6771_set_mixer_enum(card, "DAC In Mux", 0);
	mt6771_set_mixer_enum(card, "LOL Mux", 0);
	mt6771_set_mixer_enum(card, "HPL Mux", 2);
	mt6771_set_mixer_enum(card, "HPR Mux", 2);
	snd_soc_dapm_sync(card->dapm);

	mt6771_mt6358_init_jack(card);
}

static struct snd_soc_card mt6771_mt6358_card;

static void mt6771_mt6358_defaults_work_fn(struct work_struct *work)
{
	mt6771_mt6358_apply_defaults(&mt6771_mt6358_card);
}

static DECLARE_DELAYED_WORK(mt6771_mt6358_defaults_work,
			    mt6771_mt6358_defaults_work_fn);

static int mt6771_mt6358_late_probe(struct snd_soc_card *card)
{
	/*
	 * Defer default mixer routing until snd_soc_bind_card() completes and
	 * DAPM has finished creating all kcontrols and releasing its locks.
	 */
	schedule_delayed_work(&mt6771_mt6358_defaults_work,
			      msecs_to_jiffies(100));
	return 0;
}

static struct snd_soc_card mt6771_mt6358_card = {
	.name = "mtsndcard",
	.owner = THIS_MODULE,
	.dai_link = mt6771_mt6358_dai_links,
	.num_links = ARRAY_SIZE(mt6771_mt6358_dai_links),
	.late_probe = mt6771_mt6358_late_probe,
};

static int mt6771_mt6358_dev_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &mt6771_mt6358_card;
	struct device_node *platform_node;
	struct snd_soc_dai_link *dai_link;
	int i, ret;

	platform_node = of_parse_phandle(pdev->dev.of_node,
					 "mediatek,platform", 0);
	if (!platform_node)
		return dev_err_probe(&pdev->dev, -EINVAL,
				     "Property 'mediatek,platform' missing or invalid\n");

	for_each_card_prelinks(card, i, dai_link) {
		if (dai_link->platforms->name)
			continue;
		dai_link->platforms->of_node = platform_node;
	}

	INIT_DELAYED_WORK(&mt6771_priv.jack_work, mt6771_jack_poll_work_fn);
	ret = platform_get_irq_byname_optional(pdev, "accdet-eint0");
	if (ret == -EPROBE_DEFER) {
		of_node_put(platform_node);
		return ret;
	}
	mt6771_priv.jack_enabled = ret > 0;

	card->dev = &pdev->dev;

	ret = devm_snd_soc_register_card(&pdev->dev, card);
	of_node_put(platform_node);
	if (ret) {
		cancel_delayed_work_sync(&mt6771_mt6358_defaults_work);
		mt6771_mt6358_teardown_jack();
	}
	return ret;
}

static void mt6771_mt6358_dev_remove(struct platform_device *pdev)
{
	cancel_delayed_work_sync(&mt6771_mt6358_defaults_work);
	mt6771_mt6358_teardown_jack();
}

static const struct of_device_id mt6771_mt6358_dt_match[] = {
	{ .compatible = "mediatek,mt6771-mt6358-sound", },
	{}
};
MODULE_DEVICE_TABLE(of, mt6771_mt6358_dt_match);

static struct platform_driver mt6771_mt6358_driver = {
	.driver = {
		.name = "mt6771-mt6358",
		.of_match_table = mt6771_mt6358_dt_match,
		.pm = &snd_soc_pm_ops,
	},
	.probe = mt6771_mt6358_dev_probe,
	.remove = mt6771_mt6358_dev_remove,
};
module_platform_driver(mt6771_mt6358_driver);

MODULE_DESCRIPTION("ASoC machine driver for MT6771/MT8183 with MT6358 codec");
MODULE_LICENSE("GPL");
