// SPDX-License-Identifier: GPL-2.0
//
// Minimal ASoC machine driver for MT6771/MT8183 boards with MT6358 PMIC codec
// (e.g., Unihertz Jelly 2).

#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/workqueue.h>
#include <sound/control.h>
#include <sound/soc.h>

#include "mt8183-afe-common.h"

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

	card->dev = &pdev->dev;

	ret = devm_snd_soc_register_card(&pdev->dev, card);
	of_node_put(platform_node);
	if (ret)
		cancel_delayed_work_sync(&mt6771_mt6358_defaults_work);
	return ret;
}

static void mt6771_mt6358_dev_remove(struct platform_device *pdev)
{
	cancel_delayed_work_sync(&mt6771_mt6358_defaults_work);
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
